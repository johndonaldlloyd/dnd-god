"""Deterministic encounters on the current expedition floor."""


def near(a,b):
    return abs(a%5-b%5)+abs(a//5-b//5)==1


def terrain(t):
    blocked = t["board"]["blocked"]
    free = [n for n in range(25) if str(n) not in blocked]
    high = [n for n in free if n in (17,7) or (n+t["site"])%7==0]
    cover = [n for n in free if n==t["board"].get("works") or any(near(n,int(b)) for b in blocked)]
    return high,cover


def exchange(c,at):
    t = c["trail"]
    foe = t["foe"]
    high,cover = terrain(t)
    from chapter import weapon_bonus
    hit = 3 + 2*(at in high) + weapon_bonus(c)
    loss = foe["power"] + (foe["round"]%3==0)*2
    if t.get("depth")==2 and foe["hp"]<=8:
        loss+=2
    loss += (foe.get("marked")==at) + 2*("support" in foe)
    loss -= 2*(at in cover) + (c.get("worn")=="shield")
    if c.get("joined"):
        hit += 2*(c.get("formation")=="flank")
        loss -= 2*(c.get("formation")=="screen")
    hit+=int("aim" in c.get("learned",[]))
    loss-=int("iron" in c.get("learned",[]))
    loss-=int(c.get("worn")=="blade" and "basket" in c.get("marks",[]))
    return hit,max(0,loss)


def start(t):
    spawn = next(n for n in [t["board"]["target"],17,22] if n!=t["at"])
    depth=t.get("depth",0)
    name,hp,power=ENEMIES[depth]
    t["foe"]=dict(name=name,hp=hp,power=power,at=t.pop("hunter",spawn),round=1)
    if depth:
        return f"{name} wakes. Every third strike hits harder."
    return "A toll hunter raises a crossbow. Every third shot hits harder."


def choices(c,actions):
    t=c["trail"]
    if not t.get("foe"):
        if not t["inside"] and t["site"] not in c.get("cleared",[]) and len(t.get("seen",[]))==25:
            actions["challenge"]="Challenge toll hunter · lethal"
        if "hunter" in t:
            actions["waittrail"]="Wait · patrol advances"
            actions.pop("tile"+chr(97+t["hunter"]),None)
            if t.get("pursuitVersion"):
                for key in list(actions):
                    if not key.startswith("tile"):
                        continue
                    end=ord(key[-1])-97
                    if not hunt_path(t,t["at"],end,t["hunter"]):
                        del actions[key]
                    elif near(t["hunter"],end):
                        actions[key]+=" · hunter will corner you"
            if near(t["at"],t["hunter"]):
                return {"challenge":"Fight hunter · lethal","slip":"Slip away to district"}
        return actions
    foe=t["foe"]
    hit,loss=exchange(c,t["at"])
    moves={"shoot":f"Fire · deal {hit}, take {loss if foe['hp']>hit else 0}", "escape":"Retreat · reset fight"}
    if "support" in foe:
        moves["disrupt"]=f"Drive off archer · take {max(0,loss-2)}"
    for n in range(25):
        if near(t["at"],n) and str(n) not in t["board"]["blocked"] and n not in (foe["at"],foe.get("support")):
            cost=exchange(c,n)[1]
            moves["tile"+chr(97+n)]=f"Step to {chr(65+n%5)}{1+n//5} · take {cost}"
    moves.update(orders(c))
    return moves


def resolve(c,key):
    t=c["trail"]
    if key=="challenge":
        return start(t)
    if key in orders(c):
        c["formation"]=key
        t["foe"]["ordered"]=True
        return "Iona closes ranks." if key=="screen" else "Iona slips around the flank."
    if key=="escape":
        del t["foe"]
        return "You break contact. Your wounds remain."
    foe=t["foe"]
    if key.startswith("tile"):
        t["at"]=ord(key[-1])-97
    if key=="disrupt":
        del foe["support"]
    hit,loss=exchange(c,t["at"])
    if key!="shoot":
        hit=0
    foe["hp"]-=hit
    if foe["hp"]<=0:
        if t.get("lootVersion"):
            depth=t.get("depth",0)
            t["drop"]=dict(at=foe["at"],name=foe["name"],count=depth+1)
        del t["foe"]
        if t.get("depth")==1:
            c.setdefault("keys",[]).append(t["site"])
            c["tonics"]=c.get("tonics",1)+1
            return "The watchman drops a sluice key and a tonic. The lower stair unlocks."
        if t.get("depth")==2:
            c.setdefault("crowns",[]).append(t["site"])
            c["tonics"]=c.get("tonics",1)+2
            return "The drowned crown cracks. Two tonics and the River fang are yours. Equip it in Pack."
        c.setdefault("cleared",[]).append(t["site"])
        return "The toll hunter falls. The yard is safe."
    foe.pop("ordered",None)
    foe["round"]+=1
    c["hp"]=max(0,c["hp"]-loss)
    if not c["hp"]:
        del c["trail"]
        c.update(dead=True,ending="A bolt slips past your guard. The lantern goes dark.")
        return c["ending"]
    foe["intent"]=respond(t)
    return f"You deal {hit} and take {loss}. "+foe["intent"]


ORDERS={"screen":"Iona · shield line (−2 taken)", "flank":"Iona · flank (+2 dealt)"}


def orders(c):
    t=c.get("trail",{})
    foe=t.get("foe",{})
    if not c.get("joined") or not foe or foe.get("ordered"):
        return {}
    return {k:v for k,v in ORDERS.items() if k!=c.get("formation")}


def hunt_path(t,start,end,avoid=None):
    """Shortest walkable route including endpoints. Limit search to the current yard."""
    paths=[[start]]
    seen={start,avoid}
    for path in paths:
        n=path[-1]
        if n==end:
            return path
        for m in (n-5,n-1,n+1,n+5):
            if 0<=m<25 and near(n,m) and m not in seen and str(m) not in t["board"]["blocked"]:
                paths.append(path+[m])
                seen.add(m)
    return []


def pursuit(t):
    path=hunt_path(t,t["hunter"],t["at"])
    return dict(distance=len(path)-1,next=path[1] if len(path)>2 else None)


def patrol(c):
    """Pursue the sound of looting by one reachable tile per party move."""
    t=c["trail"]
    if t["inside"] or not t["empty"] or t["site"] in c.get("cleared",[]):
        t.pop("hunter",None)
        return None
    if "hunter" not in t:
        t["hunter"]=next(n for n in (22,17,0,4,20,24,*range(25)) if str(n) not in t["board"]["blocked"] and n!=t["at"] and not near(n,t["at"]))
        return "Glass chimes in your pack. A hunter enters the yard."
    target=pursuit(t)["next"]
    if target is not None:
        t["hunter"]=target
    if near(t["hunter"],t["at"]):
        return "A hunter corners you. Slip away or stand your ground."
    return None


FLOORS = ("Light spills through the boards of the store room.",
          "The pump gallery. A watchman sleeps against the locked sluice.",
          "The drowned court. Its crowned keeper grows stronger at eight HP or below.")
ENEMIES = (("Toll hunter",11,3), ("Sluice watchman",9,2), ("Drowned regent",17,3))


def gateway(c):
    t=c["trail"]
    site=t["site"]
    depth=t.get("depth",0)
    if depth==0:
        return {"deeper":"Descend to pump gallery"}
    if depth==1:
        if site in c.get("keys",[]):
            return {"deeper":"Unlock the drowned court"}
        return {"challenge":"Wake watchman · lethal"}
    if site not in c.get("crowns",[]):
        return {"challenge":"Face regent · lethal"}
    return {}


def respond(t):
    """Choose the next intent only after resolving the announced exchange."""
    f=t["foe"]
    at=t["at"]
    def gap(n):
        return abs(n%5-at%5)+abs(n//5-at//5)
    free=[n for n in range(25) if str(n) not in t["board"]["blocked"]
          and n not in (at,f["at"],f.get("support"))]
    high,cover=terrain(t)
    steps=[n for n in free if near(n,f["at"])]
    f.pop("marked",None)
    if f["hp"]<=4 and steps:
        destination=max(steps,key=lambda n:(gap(n),n in cover))
        if gap(destination)>gap(f["at"]):
            f["at"]=destination
            return "The wounded enemy withdraws to longer range."
    if f["round"]>=3 and not f.get("called") and free:
        f.update(called=True,support=max(free,key=lambda n:(n in high,gap(n))))
        return "A second archer arrives. Break the crossfire or take 2 extra damage."
    if steps and at in cover:
        f["at"]=min(steps,key=lambda n:(gap(n),n not in high))
    f["marked"]=at
    return "Ambush on your tile. Move to avoid 1 extra damage."
