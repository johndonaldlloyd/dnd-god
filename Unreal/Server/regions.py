"""Road regions. Materialize details only for the current site and direct exits."""
import json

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
                           visits=data["visits"],trust=data.get("trust",0),
                           history=data.get("history",[]),decision=data.get("decision"),
                           food=town["food"] if town else 8+i,
                           danger=town["danger"] if town else i%4))
    return result

ACTIONS = {"share","take"}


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
    choices=[]
    if view["phase"]==0 and not local["decision"]:
        if bag["rations"]:
            choices.append(dict(key="share",label="Share food · −1 ration"))
        choices.append(dict(key="take",label="Seize supplies · +1 ration, lose trust"))
    view.update(bag=bag,choices=choices)


def act(sql,world,view,key):
    import settlements
    state=settlements.status(sql,world)
    describe(sql,world,view,state)
    if key not in {c["key"] for c in view["choices"]}:
        raise ValueError("Unavailable interaction")
    here=view["camp"]
    bag=view["bag"]
    giving=key=="share"
    bag["rations"]+=-1 if giving else 1
    record(sql,world,here,2 if giving else -2,
           "You split your loaf with my crew. I remember." if giving else
           "I still owe the crew a meal for what you took.",decision=key)
    if len(view["nearby"])>1:
        neighbor=view["nearby"][1]["id"]
        news="fed the crew" if giving else "took our winter stores"
        record(sql,world,neighbor,1 if giving else -1,f"{NAMES[here]} told me you {news}.")
    sql("""INSERT INTO caravan VALUES(?,?) ON CONFLICT(world)
           DO UPDATE SET data=excluded.data""",world,json.dumps(bag))
