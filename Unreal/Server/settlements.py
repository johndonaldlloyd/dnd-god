"""A separate civilian clock. Never spend a hero turn or resolve a quest."""
import json
import society
import time

PERIOD = 3600
MAX_CATCHUP = 7
SCHEMA = (
    """CREATE TABLE IF NOT EXISTS settlements(world TEXT PRIMARY KEY REFERENCES worlds(id),
       due BIGINT NOT NULL, data TEXT NOT NULL)""",
    "CREATE INDEX IF NOT EXISTS next_watch ON settlements(due)",
)


def found(view, residents=6):
    sites = []
    for i, name in enumerate(view["towns"]):
        sites.append(dict(name=name, food=8+i, danger=i%4, trained=0,
                          crew=[dict(xp=0,job="idle",count=residents)]))
    return dict(day=0, sites=sites, report="The watch has assembled.", running=True)


def individuals(town):
    for run in town["crew"]:
        for _ in range(run.get("count",1)):
            yield dict(xp=run["xp"],job=run["job"])


def work(town, detailed):
    # Stable roster order. Distant groups split exactly at resource thresholds.
    crew = town["crew"]
    size = sum(n.get("count",1) for n in crew)
    town["food"]=max(0,town["food"]-size)
    result = []
    veterans = 0
    for run in crew:
        remaining = run.get("count",1)
        while remaining:
            batch = 1 if detailed else remaining
            if town["food"]<6:
                job="forage"
                batch=min(batch,(8-town["food"])//3)
                town["food"]+=3*batch
            elif town["danger"]:
                job="patrol"
                batch=min(batch,town["danger"])
                town["danger"]-=batch
            else:
                job="train"
            xp=run["xp"]+1+(job=="train")
            if xp>=10:
                veterans+=batch
            if not detailed and result and result[-1]["job"]==job and result[-1]["xp"]==xp:
                result[-1]["count"]+=batch
            else:
                result.append(dict(job=job,xp=xp,count=batch))
            remaining-=batch
    town.update(crew=result,trained=veterans)


def priority(view):
    here=view["camp"]
    return sorted(range(len(view["roads"])),key=lambda i:
                  0 if i==here else 1 if view["roads"][here]&(1<<i) else 2)


def advance(state, view, days, *, full=False):
    here=view["camp"]
    order=priority(view)
    if "factions" in view:
        society.staff(state)
    for _ in range(days):
        state["day"]+=1
        for index in order:
            town=state["sites"][index]
            town["danger"]+=1+(state["day"]+index)%3
            work(town,full or index==here or view["roads"][here]&(1<<index))
        if "factions" in view:
            society.council_day(state,view)
            society.careers_day(state)
    focus = state["sites"][here]
    state["report"]=(f"{focus['name']} · {focus['food']} food · {focus['danger']} threats · "
                     f"{focus['trained']} veterans")


def summary(state,view):
    if not state:
        return None
    return dict(day=state["day"],running=state["running"],report=state["report"],
                towns=[{k:state["sites"][i][k] for k in ("name","food","danger","trained")}
                       for i in priority(view)])


def status(sql,world):
    row = sql("SELECT data FROM settlements WHERE world=?",world).fetchone()
    return json.loads(row[0]) if row else None


def toggle(sql,world,view):
    state = status(sql,world)
    if state:
        state["running"]=not state["running"]
    else:
        state=found(view)
    due = int(time.time())+PERIOD if state["running"] else 0
    sql("""INSERT INTO settlements VALUES(?,?,?) ON CONFLICT(world)
           DO UPDATE SET due=excluded.due,data=excluded.data""",world,due,json.dumps(state))


def due_worlds(db,now):
    with db.transaction(False) as sql:
        return [w for w, in sql("SELECT world FROM settlements WHERE due>0 AND due<=? ORDER BY due,world LIMIT 32",now)]


def tick(db,world,now):
    from engine import simulate
    with db.transaction() as sql:
        sql("SELECT id FROM worlds WHERE id=?"+(" FOR UPDATE" if db.pg else ""),world).fetchone()
        due,data = sql("SELECT due,data FROM settlements WHERE world=?",world).fetchone()
        if not due or due>now:
            return False
        elapsed = 1+(now-due)//PERIOD
        state = json.loads(data)
        lead,guest,version = sql("SELECT lead,guest,version FROM worlds WHERE id=?",world).fetchone()
        save,flag = db.checkpoint(sql,world,version)
        _,view = simulate(f"step {int(bool(guest))} {flag} 0 -",save)
        days = min(elapsed,MAX_CATCHUP)
        advance(state,view,days)
        sql("UPDATE settlements SET due=?,data=? WHERE world=?",due+elapsed*PERIOD,json.dumps(state),world)
        db.append(sql,world,version+1,lead,f"clock-{version}",f"settlements +{days}",save,flag)
        return True
