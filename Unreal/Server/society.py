"""Deterministic civilian decisions on the campaign road graph."""
import json

BANNERS=(("Pilgrims","Millers","Toll Guard"),("Caravans","Free Wells","Ash Riders"),
         ("Keepers","Frost Kin","Ice Wardens"))
PAIRS=((0,1),(0,2),(1,2))
CAREERS={"recruit","warden","steward"}
ACTIONS=CAREERS|{"dawn","mediate","buy","sell"}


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
    trading_day(state,view)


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
    quote(view,state,controls)
    career_view(view,state,controls)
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
    elif key in CAREERS:
        appoint(view,state,key)
    elif key in ("buy","sell"):
        trade(view,state,key)
    elif key=="mediate":
        view["bag"]["rations"]-=1
        c["peace"]=2
        c["relations"]=[max(-1,x) for x in c["relations"]]
        news(state,"The caravan hosted a two-day ceasefire.")
    sql("""INSERT INTO settlements VALUES(?,0,?) ON CONFLICT(world)
           DO UPDATE SET data=excluded.data""",world,json.dumps(state))


def stock(town):
    return town.setdefault("market",dict(grain=2,coins=12))


def price(town):
    return max(2, min(12, 10-town["food"]//2+town["danger"]))


def trading_day(state,view):
    towns=state["sites"]
    c=state["council"]
    for i,town in enumerate(towns):
        store=stock(town)
        store["grain"]=min(30,store["grain"]+1+i%3)
        batches=min(store["grain"]//2,1+town["trained"]//2)
        store["grain"]-=2*batches
        town["food"]+=3*batches
    for i,j in borders(view):
        pair=tuple(sorted((c["owners"][i],c["owners"][j])))
        score=c["relations"][PAIRS.index(pair)] if pair in PAIRS else 3
        if score<=-3:
            continue
        source,target=sorted((i,j),key=lambda k:towns[k]["food"],reverse=True)
        seller,buyer=towns[source],towns[target]
        if seller["food"]-buyer["food"]<5:
            continue
        cost=1 if score>=3 else 2
        if buyer["market"]["coins"]<cost:
            continue
        buyer["market"]["coins"]-=cost
        seller["market"]["coins"]+=cost
        seller["food"]-=2
        buyer["food"]+=2
        news(state,f"{seller['name']} sent food to {buyer['name']} for {cost} coins.")


def quote(view,state,controls):
    town=state["sites"][view["camp"]]
    market=stock(town)
    ask=price(town)
    bid=max(1,ask-2)
    purse=view["bag"].get("silver",12)
    view["market"]=dict(**market,food=town["food"],ask=ask,bid=bid,silver=purse)
    if view["phase"]==0:
        if town["food"]>=1 and purse>=ask:
            controls.append("buy")
        if view["bag"]["rations"] and market["coins"]>=bid:
            controls.append("sell")


def trade(view,state,key):
    town=state["sites"][view["camp"]]
    market=stock(town)
    deal=view["market"]
    count=1 if key=="buy" else -1
    payment=deal["ask"] if count==1 else -deal["bid"]
    town["food"]-=count
    market["coins"]+=payment
    view["bag"]["rations"]+=count
    view["bag"]["silver"]=deal["silver"]-payment
    news(state,f"{town['name']} · Caravan {'bought' if count==1 else 'sold'} one ration for {abs(payment)} silver.")


def staff(state):
    if "staff" not in state:
        state["staff"]=[new_hire(i,1,state["day"]) for i in range(len(state["sites"]))]
        state["retired"]=[]
    return state["staff"]


def new_hire(i,generation,day):
    name=("Una","Vale","Fenn","Sera","Pell","Kest","Ansel","Etta","Tove")[i]
    return dict(name=name if generation==1 else f"{name} {generation}",generation=generation,
                since=day,rank="Apprentice",role="Undecided",xp=0,joined=False,
                log=[f"Day {day} · Entered service."])


def careers_day(state):
    roster=staff(state)
    for i,person in enumerate(roster):
        town=state["sites"][i]
        person["xp"]+=2 if person["joined"] else 1
        xp=person["xp"]
        if person["rank"]=="Apprentice" and xp>=3:
            person["rank"]="Specialist"
            if person["role"]=="Undecided":
                person["role"]="Warden" if town["danger"] or i%2 else "Steward"
            person["log"].append(f"Day {state['day']} · Qualified as {person['role']}.")
        if person["rank"]=="Specialist" and xp>=10:
            person["rank"]="Captain"
            person["log"].append(f"Day {state['day']} · Promoted to captain.")
        amount=2 if person["rank"]=="Captain" else 1
        if person["role"]=="Warden":
            town["danger"]=max(0,town["danger"]-amount)
        elif person["role"]=="Steward":
            town["food"]+=amount
        if state["day"]-person["since"]>=120:
            replacement=new_hire(i,person["generation"]+1,state["day"])
            person["log"].append(f"Day {state['day']} · Retired. Succeeded by {replacement['name']}.")
            state["retired"].append(dict(**person,site=i))
            roster[i]=replacement
            news(state,f"{replacement['name']} took over at {town['name']}.")


def career_view(view,state,controls):
    roster=staff(state)
    here=view["camp"]
    person=roster[here]
    if view["phase"]==0:
        if not person["joined"] and view["nearby"][0]["trust"]>=1 and view["bag"]["rations"]:
            controls.append("recruit")
        if person["joined"] and person["role"]=="Undecided":
            controls.extend(["warden","steward"])
    view["staff"]=dict(local=person,
        command=[dict(name=p["name"],rank=p["rank"],town=view["towns"][i],role=p["role"])
                 for i,p in enumerate(roster) if p["joined"]],
        alumni=[p for p in state["retired"] if p["site"]==here][-3:])


def appoint(view,state,key):
    person=staff(state)[view["camp"]]
    if key=="recruit":
        view["bag"]["rations"]-=1
        person["joined"]=True
        line="Joined the caravan's local guard."
    else:
        person["role"]=key.title()
        line="Assigned to the "+person["role"]+" path."
    person["log"].append(f"Day {state['day']} · {line}")
    news(state,person["name"]+" · "+line)
