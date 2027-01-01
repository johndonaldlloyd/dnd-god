"""Road regions. Materialize details only for the current site and direct exits."""
import json
import society

SCHEMA = (
    """CREATE TABLE IF NOT EXISTS caravan(
       world TEXT PRIMARY KEY REFERENCES worlds(id), data TEXT NOT NULL)""",
    """CREATE TABLE IF NOT EXISTS regions(
       world TEXT REFERENCES worlds(id), site INTEGER, data TEXT NOT NULL,
       PRIMARY KEY(world,site))""",
)
NAMES = ("Nell","Oren","Suri","Bran","Iris","Teva","Dain","Ash","Roe")
TRADES = ("miller","ferryman","herbalist","shepherd","scribe","weaver","smith","scout","warden")


def window(view):
    here = view["camp"]
    return [here]+[i for i in range(len(view["towns"])) if view["roads"][here] & (1<<i)]


def default(site):
    return {"visits":int(site==0)}


def write(sql, world, site, data):
    sql("""INSERT INTO regions VALUES(?,?,?) ON CONFLICT(world,site)
           DO UPDATE SET data=excluded.data""",world,site,json.dumps(data))


def arrive(sql,world,site):
    row = sql("SELECT data FROM regions WHERE world=? AND site=?",world,site).fetchone()
    data = json.loads(row[0]) if row else default(site)
    data["visits"]+=1
    write(sql,world,site,data)


def stream(sql,world,view,civilians):
    sites = window(view)
    marks = ",".join("?" for _ in sites)
    loaded = {i:json.loads(data) for i,data in
              sql(f"SELECT site,data FROM regions WHERE world=? AND site IN ({marks})",world,*sites)}
    result = []
    for i in sites:
        data = loaded.get(i,default(i))
        town = civilians["sites"][i] if civilians else None
        result.append(dict(id=i,name=view["towns"][i],resident=NAMES[i],trade=TRADES[i],
                           visits=data["visits"],trust=min(5,data.get("trust",0)+int(str(i) in view.get("favors",{}))),
                           history=data.get("history",[]),decision=data.get("decision"),
                           food=town["food"] if town else 8+i,
                           danger=town["danger"] if town else i%4))
    return result

MISSIONS = {"accept","resolve","abandon"}
ACTIONS = {"share","take","hold","advance","cautious"} | MISSIONS | society.ACTIONS


def party(sql,world):
    row = sql("SELECT data FROM caravan WHERE world=?",world).fetchone()
    return json.loads(row[0]) if row else {"rations":3}


def record(sql,world,site,delta,line,**fields):
    row = sql("SELECT data FROM regions WHERE world=? AND site=?",world,site).fetchone()
    d = json.loads(row[0]) if row else default(site)
    d.update(fields)
    d["trust"]=max(-5,min(5,d.get("trust",0)+delta))
    d["history"]=(d.get("history",[])+[line])[-5:]
    write(sql,world,site,d)


def describe(sql,world,view,civilians):
    view["nearby"]=stream(sql,world,view,civilians)
    bag=party(sql,world)
    local=view["nearby"][0]
    history=local["history"]
    view["greeting"]=history[-1] if history else "Half the road crew came back hungry. Can you spare a ration?"
    if str(local["id"]) in view.get("favors",{}):
        view["greeting"]="You came through for us. There’s always room for you at this table."
    choices=[]
    if view["phase"]==0 and not local["decision"]:
        if bag["rations"]:
            choices.append(dict(key="share",label="Share food · −1 ration"))
        choices.append(dict(key="take",label="Seize supplies · +1 ration, lose trust"))
    view.update(bag=bag,choices=choices)
    society.describe(view,civilians)
    view["routine"]=routine(local, (civilians or {}).get("day",0) + view.get("day",0), view["watches"])
    choices.extend(quest_choices(view))
    advise(view)
    if view["phase"]==2:
        choices.extend(dict(key=k,label=k.title()) for k in STANCES if k!=bag.get("stance","advance"))


def act(sql,world,view,key):
    import settlements
    state=settlements.status(sql,world)
    describe(sql,world,view,state)
    if key not in society.ACTIONS and key not in {c["key"] for c in view["choices"]}:
        raise ValueError("Unavailable interaction")
    here=view["camp"]
    bag=view["bag"]
    if key in society.ACTIONS:
        society.act(sql,world,view,state,key)
    elif key in STANCES:
        bag["stance"]=key
    elif key in MISSIONS:
        mission(sql,world,view,state,key)
    else:
        giving=key=="share"
        bag["rations"]+=-1 if giving else 1
        record(sql,world,here,2 if giving else -2,
               "You split your loaf with my crew. I remember." if giving else
               "I still owe the crew a meal for what you took.",decision=key)
        if len(view["nearby"])>1:
            neighbor=view["nearby"][1]["id"]
            news="fed the crew" if giving else "took our winter stores"
            record(sql,world,neighbor,1 if giving else -1,f"{NAMES[here]} told me you {news}.")
    if key not in STANCES and key not in society.ACTIONS:
        react(bag,key)
    sql("""INSERT INTO caravan VALUES(?,?) ON CONFLICT(world)
           DO UPDATE SET data=excluded.data""",world,json.dumps(bag))

def offer(view):
    local,*neighbors=view["nearby"]
    if view["phase"]!=0 or local["trust"]<0 or not view["watches"]:
        return None
    candidates=[]
    for town in neighbors:
        if town["id"]==8 or view["watches"]<=view["costs"][town["id"]]:
            continue
        if town["danger"]>0:
            candidates.append((town["danger"],"patrol",town["id"]))
        if town["food"]<10 and view["bag"]["rations"]:
            candidates.append((10-town["food"],"relief",town["id"]))
    if not candidates:
        return None
    urgency,kind,dest=max(candidates)
    return dict(kind=kind,dest=dest,origin=local["id"],severity=urgency,
                title=("Deliver provisions to " if kind=="relief" else "Secure the road to ")+view["towns"][dest])


def quest_choices(view):
    bag=view["bag"]
    active=bag.get("quest")
    view["offer"]=None
    if active:
        choices=[dict(key="abandon",label="Abandon · lose trust")]
        if active["dest"]==view["camp"] and view["phase"]==0:
            choices.insert(0,dict(key="resolve",label="Finish work · earn 1 seal"))
        return choices if view["phase"]!=2 else []
    job=offer(view)
    if not job or job["origin"] in bag.get("closed",[]):
        return []
    view["offer"]=job
    cost=" · pack 1 ration" if job["kind"]=="relief" else ""
    return [dict(key="accept",label="Accept"+cost)]


def mission(sql,world,view,state,key):
    import settlements
    bag=view["bag"]
    if key=="accept":
        job=bag["quest"]=view["offer"]
        if job["kind"]=="relief":
            bag["rations"]-=1
        record(sql,world,job["origin"],0,"I will tell the others you are on your way.")
        return
    job=bag.pop("quest")
    bag.setdefault("closed",[]).append(job["origin"])
    if key=="abandon":
        if job["kind"]=="relief":
            bag["rations"]+=1
        record(sql,world,job["origin"],-1,"The crew waited until dusk. You never came.")
        return
    if state is None:
        state=settlements.found(view)
        state["running"]=False
    town=state["sites"][job["dest"]]
    if job["kind"]=="relief":
        town["food"]+=4
        message="Your provisions will feed the night shift."
    else:
        town["danger"]=0
        message="Our scouts made it home safely."
    state["report"]=town["name"]+" · "+message
    sql("""INSERT INTO settlements VALUES(?,0,?) ON CONFLICT(world)
           DO UPDATE SET data=excluded.data""",world,json.dumps(state))
    record(sql,world,job["dest"],2,message)
    record(sql,world,job["origin"],1,"You kept your word. Our doors are open to you.")
    bag["seals"]=bag.get("seals",0)+1

STANCES = ("advance","hold","cautious")


def react(bag,key):
    aid = bag.setdefault("aid",{"Lark":0,"Tarn":0})
    shifts={"share":(1,-1),"take":(-2,0),"resolve":(1,1),"abandon":(-1,-1)}
    for name,change in zip(("Lark","Tarn"),shifts.get(key,(0,0))):
        aid[name]=max(-3,min(3,aid[name]+change))
    if aid["Lark"]>=2 and not bag.get("gift"):
        bag["gift"]=True
        bag["rations"]+=1
    bag["last"]=key


def advise(view):
    bag=view["bag"]
    mood=bag.get("aid",{})
    lark,tarn=mood.get("Lark",0),mood.get("Tarn",0)
    local=view["nearby"][0]
    last=bag.get("last")
    task=bag.get("quest")
    if view["phase"]==2:
        first="Watch the wire in the middle lane." if "!" in view["tiles"] else "The west approach is clear of wire."
        second="Brace before you risk another hit." if view["hp"][0]<=4 else "Open the gate to cut across the center."
        if "#" not in view["tiles"]:
            second="The gate is down. We can close the distance."
    elif task:
        first="They are counting on that delivery." if task["kind"]=="relief" else "Check the roadside for survivors."
        second="Finish the job here." if task["dest"]==local["id"] else "Our orders take us to "+view["towns"][task["dest"]]+"."
    elif last=="take":
        first="We just took supper from a family. I won’t defend that."
        second="We needed provisions. Expect a cold reception."
    elif last=="share":
        first="I added a ration from my pack." if bag.get("gift") and lark==2 else "They will remember your kindness."
        second="And who feeds us if the pass closes?"
    elif last=="abandon":
        first="Someone else has to walk that road now."
        second="We gave our word. Next time, finish it."
    elif view["phase"]==1:
        first="Show the ledger after hearing their terms." if view["receipt"] else "Let them speak before drawing steel."
        second="Take stock of the price before committing."
    else:
        first="We can spare food today." if bag["rations"]>1 else "Our provisions are running low."
        second="Patrols first. This road is exposed." if local["danger"] else "Keep a watch in reserve for the climb."
    view["council"]=[dict(name="Lark",bond=lark,line=first),dict(name="Tarn",bond=tarn,line=second)]


WORK = ("Grinding rye", "Checking the moorings", "Drying feverfew",
        "Counting lambs", "Copying petitions", "Mending sails",
        "Tempering nails", "Marking safe paths", "Inspecting permits")


def routine(local, day, watches):
    # Rotate shifts on settlement days and advance on travel watches.
    shift = (day - watches + local["id"]) % 4
    stop = shift
    task = ("Opening the stalls", WORK[local["id"]], "Sharing supper", "Keeping watch")[shift]
    if local["danger"] >= 6:
        stop, task = 3, "Barricading the approach"
    elif local["trust"] < 0:
        stop, task = 1, "Locking the storeroom"
    elif local["food"] < 5:
        stop, task = 0, "Rationing the last sacks"
    elif local["decision"] == "share" and shift != 3:
        stop, task = 2, "Feeding the road crew"
    return dict(shift=("Dawn", "Day", "Dusk", "Night")[shift], stop=stop, task=task)


def commission(c,local):
    """Freeze an accepted need until the player returns or releases it."""
    site=local["id"]
    patron=local["resident"]
    completed=c.get("favors",{})
    if c.get("request"):
        return c["request"]
    if str(site) in completed:
        return None
    if local["trust"]<0:
        reason,task="You cost us supplies. Help me make it right.","medicine"
    elif local["danger"]>=3 and site not in c.get("cleared",[]):
        reason,task="The patrols have driven my crew indoors.","cleared"
    elif local["food"]<10 and site not in c.get("searched",[]):
        reason,task="Stores are low. Find out what the old store room holds.","searched"
    elif local["trust"]>0 and site not in c.get("keys",[]):
        reason,task="I trust you with this. The pumps fell silent last night.","keys"
    elif site not in c.get("searched",[]):
        reason,task="A light came on in the abandoned house.","searched"
    else:
        reason,task="The infirmary needs another dose.","medicine"
    goal={"medicine":"Give one rosehip tonic","cleared":"Defeat the yard hunter",
          "searched":"Recover the store room supplies","keys":"Recover the sluice key"}[task]
    return dict(patron=patron,town=local["name"],site=site,reason=reason,goal=goal,task=task)


def request_panel(c,local,locked=False):
    job=commission(c,local)
    if not job:
        return None
    actions={}
    active=bool(c.get("request"))
    if not locked and not any(c.get(k) for k in ("trail","ending","fighting","dead")):
        if not active:
            actions["pledge"+job["task"]]="Accept request"
        else:
            actions["releasejob"]="Release request"
            complete=(c.get("tonics",1)>0 if job["task"]=="medicine"
                      else job["site"] in c.get(job["task"],[]))
            if complete and local["id"]==job["site"]:
                actions["deliverjob"]="Hand over 1 tonic" if job["task"]=="medicine" else "Report success"
    return dict(job,active=active,actions=actions)


def respond(c,local,key):
    panel=request_panel(c,local)
    if not panel or key not in panel["actions"]:
        raise ValueError("Request unavailable")
    if key.startswith("pledge"):
        c["request"]=commission(c,local)
        line=panel["goal"]
    elif key=="releasejob":
        del c["request"]
        line="The commission is open again."
    else:
        job=c.pop("request")
        if job["task"]=="medicine":
            c["tonics"]=c.get("tonics",1)-1
        c.setdefault("favors",{})[str(local["id"])]=job["task"]
        line=f'{job["patron"]} rewards your help. +100 XP · +1 shard · +1 trust'
    c["log"]=(c["log"]+[line])[-8:]
