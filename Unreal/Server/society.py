"""Deterministic civilian decisions on the campaign road graph."""
import json

BANNERS=(("Pilgrims","Millers","Toll Guard"),("Caravans","Free Wells","Ash Riders"),
         ("Keepers","Frost Kin","Ice Wardens"))
PAIRS=((0,1),(0,2),(1,2))
ACTIONS={"dawn","mediate"}


def prepare(state,view):
    if "council" not in state:
        state["council"]=dict(owners=list(view["factions"]),relations=[1,-2,0],
                              peace=0,history=[])
    return state["council"]


def relation(score):
    return "War" if score<=-3 else "Rivalry" if score<0 else "Allied" if score>=3 else "Neutral"


def news(state,line):
    history=state["council"]["history"]
    history.append(f"Day {state['day']} · {line}")
    del history[:-6]


def borders(view):
    for i,edges in enumerate(view["roads"]):
        for j in range(i+1,len(view["roads"])):
            if edges & (1<<j):
                yield i,j


def council_day(state,view):
    c=prepare(state,view)
    names=BANNERS[view["region"]]
    towns=state["sites"]
    for k,(a,b) in enumerate(PAIRS):
        owners=c["owners"]
        links=[(i,j) for i,j in borders(view) if {owners[i],owners[j]}=={a,b}]
        old=c["relations"][k]
        tension=any(min(towns[i]["food"],towns[j]["food"])<7 or
                    towns[i]["danger"]+towns[j]["danger"]>=3 for i,j in links)
        delta=1 if c["peace"] or not links else -1 if tension or old<0 else 1
        score=max(-4,min(4,old+delta))
        c["relations"][k]=score
        if relation(old)!=relation(score):
            news(state,f"{names[a]} / {names[b]} · {relation(score)}")
        if score>-3 or c["peace"]:
            continue
        for i,j in links:
            strong,weak=sorted((i,j),key=lambda n:towns[n]["trained"]+towns[n]["food"]-towns[n]["danger"],reverse=True)
            if towns[strong]["food"]<2 or weak in (0,4,8) or towns[strong]["food"]<=towns[weak]["food"]:
                continue
            owners[weak]=owners[strong]
            towns[strong]["food"]-=2
            towns[weak]["danger"]+=2
            news(state,f"{names[owners[strong]]} took {towns[weak]['name']}.")
            break
    c["peace"]=max(0,c["peace"]-1)


def describe(view,state):
    import settlements
    if not state:
        state=settlements.found(view)
        state["running"]=False
    c=prepare(state,view)
    names=BANNERS[view["region"]]
    view["society"]=dict(day=state["day"],peace=c["peace"],history=c["history"],
        banners=names,owners=c["owners"],
        relations=[dict(pair=f"{names[a]} / {names[b]}",status=relation(c["relations"][k]))
                   for k,(a,b) in enumerate(PAIRS)])
    controls=["dawn"]
    if view["bag"]["rations"] and not c["peace"]:
        controls.append("mediate")
    view["worldActions"]=controls if not view.get("tiles") else []


def act(sql,world,view,state,key):
    import settlements
    if key not in view["worldActions"]:
        raise ValueError("Council action unavailable")
    if not state:
        state=settlements.found(view)
        state["running"]=False
    c=prepare(state,view)
    if key=="dawn":
        settlements.advance(state,view,1)
    elif key=="mediate":
        view["bag"]["rations"]-=1
        c["peace"]=2
        c["relations"]=[max(-1,x) for x in c["relations"]]
        news(state,"The caravan hosted a two-day ceasefire.")
    sql("""INSERT INTO settlements VALUES(?,0,?) ON CONFLICT(world)
           DO UPDATE SET data=excluded.data""",world,json.dumps(state))
