"""Deterministic encounters on the current expedition floor."""


def near(a,b):
    return abs(a%5-b%5)+abs(a//5-b//5)==1


def terrain(t):
    blocked = t["board"]["blocked"]
    free = [n for n in range(25) if str(n) not in blocked]
    high = [n for n in free if n in (17,7) or (n+t["site"])%7==0]
    cover = [n for n in free if any(near(n,int(b)) for b in blocked)]
    return high,cover


def exchange(c,at):
    t = c["trail"]
    foe = t["foe"]
    high,cover = terrain(t)
    hit = 3 + 2*(at in high) + (c.get("worn")=="blade")
    loss = foe["power"] + (foe["round"]%3==0)*2
    loss -= 2*(at in cover) + (c.get("worn")=="shield")
    if c.get("joined"):
        hit += 2*(c.get("formation")=="flank")
        loss -= 2*(c.get("formation")=="screen")
    return hit,max(0,loss)


def start(t):
    spawn = next(n for n in [t["board"]["target"],17,22] if n!=t["at"])
    t["foe"]=dict(name="Toll hunter", hp=11, power=3, at=spawn, round=1)
    return "A toll hunter raises a crossbow. Every third shot hits harder."


def choices(c,actions):
    t=c["trail"]
    if not t.get("foe"):
        if not t["inside"] and t["site"] not in c.get("cleared",[]) and len(t.get("seen",[]))==25:
            actions["challenge"]="Challenge toll hunter · lethal"
        return actions
    foe=t["foe"]
    hit,loss=exchange(c,t["at"])
    moves={"shoot":f"Fire · deal {hit}, take {loss if foe['hp']>hit else 0}", "escape":"Retreat · reset fight"}
    for n in range(25):
        if near(t["at"],n) and str(n) not in t["board"]["blocked"] and n!=foe["at"]:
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
    hit,loss=exchange(c,t["at"])
    if key!="shoot":
        hit=0
    foe["hp"]-=hit
    if foe["hp"]<=0:
        del t["foe"]
        c.setdefault("cleared",[]).append(t["site"])
        return "The toll hunter falls. The yard is safe."
    foe.pop("ordered",None)
    foe["round"]+=1
    c["hp"]=max(0,c["hp"]-loss)
    if not c["hp"]:
        del c["trail"]
        c.update(dead=True,ending="A bolt slips past your guard. The lantern goes dark.")
        return c["ending"]
    return f"You deal {hit} and take {loss}. The hunter reloads."


ORDERS={"screen":"Iona · shield line (−2 taken)", "flank":"Iona · flank (+2 dealt)"}


def orders(c):
    t=c.get("trail",{})
    foe=t.get("foe",{})
    if not c.get("joined") or not foe or foe.get("ordered"):
        return {}
    return {k:v for k,v in ORDERS.items() if k!=c.get("formation")}
