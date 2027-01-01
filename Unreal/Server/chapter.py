"""Optional, versioned story layer over the native expedition checkpoints."""
import json

SCHEMA=("""CREATE TABLE IF NOT EXISTS chapters(
    world TEXT REFERENCES worlds(id), version INTEGER, data TEXT NOT NULL,
    PRIMARY KEY(world,version))""",)
VOWS=("Shelter the stranded","Expose the toll ring","Bring the missing home")
TRAITS=("Patient","Defiant","Watchful")


PITCHES=(
    ("Bells of Highvale","The harvest vanished on a river that keeps its own accounts."),
    ("The Ember Toll","Ash covers the ferry tracks. The convoy vanished before dawn."),
    ("Salt and Silence","There is one night left before the ice closes the pass."),
)
LAWS=("Sanctuary","Blood toll","Rising water")
TONES=("Heroic","Uneasy","Dread")


def settings(draft,region):
    title,premise=PITCHES[region]
    result={}
    for name,default,size in [("title",title,48),("premise",premise,400),("mystery","Who paid for the missing twelve?",160)]:
        value=draft.get(name,"")
        if not isinstance(value,str) or len(value)>size or any(0xD800<=ord(ch)<=0xDFFF for ch in value):
            raise ValueError
        result[name]=value.strip() or default
    for name,labels in [("tone",TONES),("law",LAWS)]:
        index=draft.get(name,region)
        if type(index)!=int or not 0<=index<len(labels):
            raise ValueError
        result[name]=labels[index]
    return result


def start(command, draft):
    if not isinstance(draft,dict):
        raise ValueError
    vow=draft.get("vow",0)
    trait=draft.get("trait",0)
    if any(type(n)!=int or not 0<=n<3 for n in (vow,trait)):
        raise ValueError
    region,role,kin,past,dye,risk=map(int,command.split()[2:8])
    return dict(schema=1,campaign=settings(draft,region),region=region,role=role,kin=kin,past=past,dye=dye,risk=risk,
                vow=VOWS[vow],trait=TRAITS[trait],hp=10+(role==0)*4,log=[])


def save(sql,world,version,data):
    sql("INSERT INTO chapters VALUES(?,?,?)",world,version,json.dumps(data))


def load(sql,world,version):
    row=sql("SELECT data FROM chapters WHERE world=? AND version<=? ORDER BY version DESC LIMIT 1",
            world,version).fetchone()
    if row:
        result=json.loads(row[0])
        if result.get("schema")!=1:
            raise RuntimeError("Unknown story revision")
        result.setdefault("campaign",settings({},result["region"]))
        return result
    # Legacy expeditions retain the original hero and difficulty.
    original=sql("SELECT action FROM events WHERE world=? AND version=0",world).fetchone()
    return start(original[0],{})


PLACES={
    "quay":("The silent ferry","A bell sounds under the river. Twelve people wait on the far bank. Someone has struck every name from the passenger list."),
    "chapel":("Chapel of the sounding bell","The bell rope is dry above your head. Below it, wet handprints lead to a loose flagstone."),
    "ferry":("The ferryman’s kitchen","A woman holds a key close to the stove. “My brother took the midnight crossing. I’ve kept his supper warm for three days.”"),
    "bridge":("The collector’s bridge","A masked man sets a hook across the road. “Twelve fares. Pay what the river is owed.”"),
}
EXITS={"quay":["chapel","ferry","bridge"],"chapel":["quay","bridge"],"ferry":["quay","bridge"],"bridge":["quay"]}


# Optional chapter content. Older checkpoints have no bell or landing fields.
BELL_ORDER=(("sun","reed","moon"),("reed","moon","sun"),("moon","sun","reed"))
VERSES=("Dawn wakes the reeds. The moon is last to rise.",
        "Reeds bow to the moon before the sun returns.",
        "Moon fades. Sun rises. Reeds stir last.")


def landing_options(c):
    moves={"ascend":"Return to the chapel"}
    if not c.get("ledger"):
        moves["chest"]="Open the customs chest"
    if not c.get("gate"):
        if c.get("braced") or c.get("joined"):
            moves["winch"]="Raise the gate together · no injury"
        else:
            moves["winch"]="Force the winch · lose up to 2 HP, minimum 1"
    else:
        moves["rescue"]="Ferry the twelve to safety · collector escapes"
        if c.get("ledger") and c.get("proof"):
            moves["arrest"]="Deliver both records to the watch · rescue the twelve and arrest the collector"
    return moves


def ring(c,key):
    notes=c.get("bells",[])+[key]
    if len(notes)<3:
        c["bells"]=notes
        return f"The {key} bell sounds. Something shifts below the floor."
    c["bells"]=[]
    if tuple(notes)==BELL_ORDER[c["region"]]:
        c["passage"]=True
        return "A brass latch clicks. The slab swings up, revealing stairs into blue light."
    c["alarm"]=True
    return "The bells fall silent. A whistle answers from the bridge. The collector is on alert (+2 HP once per fight). Try again."



def connected(blocked):
    seen = {22}
    todo = [22]
    for tile in todo:
        for n in (tile-5, tile+5, tile-1, tile+1):
            if 0 <= n < 25 and abs(n%5 - tile%5) <= 1 and n not in blocked and n not in seen:
                seen.add(n)
                todo.append(n)
    return seen


def floor(seed, indoor):
    # Stable across Python versions. Reject any obstacle that seals a passage.
    import hashlib
    digest = hashlib.sha256(f"bank-v1/{seed}/{indoor}".encode()).digest()
    target = 1 + digest[25]%3
    blocked = {}
    for cell in sorted(range(25), key=digest.__getitem__):
        if cell in (22, target, target+5, 17):
            continue
        prop = (4, 4, 8) if indoor else (3, 5, 6, 7, 8)
        blocked[cell] = prop[digest[cell]%len(prop)]
        if len(connected(blocked)) + len(blocked) != 25:
            del blocked[cell]
        if len(blocked) == (5 if indoor else 7):
            break
    return dict(blocked=blocked, target=target, building=digest[26]%3, tint=digest[27]%3)


def distance(a,b):
    return abs(a%5-b%5)+abs(a//5-b//5)


def floor_id(t):
    key = f'{t["site"]}/{int(t["inside"])}/{t.get("depth",0)}'
    if t.get("route"):
        key="road/"+t["route"]["edge"]
    return key


def reveal(c, survey=False):
    t=c["trail"]
    key=floor_id(t)
    maps = c.setdefault("maps", {})
    lit = [n for n in range(25) if distance(n,t["at"]) <= 2]
    t["lit"] = lit
    t["seen"] = maps[key] = sorted(set(maps.get(key, [])) | set(range(25) if survey else lit))


def visible_chapter(c):
    if "trail" not in c:
        return c
    t = c["trail"]
    seen = t.get("seen",range(25))
    b = t["board"]
    clipped = dict(b, blocked={n:p for n,p in b["blocked"].items() if int(n) in seen})
    if b["target"] not in seen:
        clipped.update(target=None, building=None)
    if "hunter" in t:
        import vault
        return dict(c,trail=dict(t,board=clipped,pursuit=vault.pursuit(t)))
    if t.get("foe"):
        import vault
        high, cover = vault.terrain(t)
        return dict(c,trail=dict(t,board=clipped,high=high,cover=cover))
    return dict(c,trail=dict(t,board=clipped))


def trail_options(c):
    import vault
    trail=c["trail"]
    board = trail["board"]
    actions = {"backtrack":"Leave building" if trail["inside"] else "Return to district"}
    if trail.get("depth"):
        actions["backtrack"]="Climb one floor"
    known = trail.get("seen",range(25))
    if trail.get("drop"):
        actions["collect"]=f'Collect shards × {trail["drop"]["count"]}'
    if trail.get("terrainVersion") and not trail.get("foe") and "works" not in trail["board"]:
        for cell in sorted(map(int,board["blocked"])):
            if cell in known and distance(cell,trail["at"])==1:
                label=f"Clear {chr(65+cell%5)}{1+cell//5} · build cover"
                actions["clear"+chr(97+cell)]=label+(" · patrol advances" if "hunter" in trail else "")
    if len(known)<25:
        actions["survey"]="Survey the area"
    for n in known:
        if str(n) not in board["blocked"] and n != trail["at"]:
            actions["tile"+chr(97+n)] = f"Walk to {chr(65+n%5)}{1+n//5}"
    if trail.get("route"):
        route=trail["route"]
        if board["target"]==trail["at"]:
            actions["cross"]=f'Continue to {route["name"]} · {route["cost"]} watches'
            if route["edge"] not in c.get("gathered",[]):
                actions["gather"]=("Gather rosehips · +1 tonic","Recover fen iron · +1 shard","Salvage metal · +1 shard")[route["kind"]]
        return actions
    if board["target"] == trail["at"]:
        if not trail["inside"]:
            actions["enter"] = "Go inside"
        elif trail.get("depth") or trail["empty"]:
            actions.update(vault.gateway(c))
        elif not trail["empty"]:
            actions["salvage"] = "Take rosehip tonic"
    return vault.choices(c,actions)


def travel(c, key, world, site):
    if key == "explore":
        seed = f'{world}/{c["region"]}/{site}'
        c["trail"] = dict(seed=seed, site=site, inside=False, at=22, pursuitVersion=1, terrainVersion=1, lootVersion=1,
                          empty=site in c.get("searched", []))
        set_floor(c["trail"],c)
        reveal(c)
        return "A thin curl of smoke above the roofs. Someone left in a hurry."
    import vault
    trail = c["trail"]
    # Shards are derived from victory flags. A drop temporarily reserves its
    # share. Removing it makes those shards spendable exactly once.
    if key=="collect":
        count=trail.pop("drop")["count"]
        return f"Forge shards collected × {count}."
    if key in ("deeper","backtrack","enter"):
        trail.pop("drop",None)
    if key=="deeper" or (key=="backtrack" and trail.get("depth")):
        going_down=key=="deeper"
        trail["depth"]=trail.get("depth",0)+(1 if going_down else -1)
        set_floor(trail,c)
        trail["at"]=22 if going_down else trail["board"]["target"]
        reveal(c)
        return vault.FLOORS[trail["depth"]]
    if key.startswith("clear"):
        cell=ord(key[-1])-97
        c.setdefault("earthworks",{})[floor_id(trail)]=cell
        del trail["board"]["blocked"][str(cell)]
        trail["board"]["works"]=cell
        line="A new path opens. The low barricade blocks 2 damage while you stand there."
        return line+" "+(vault.patrol(c) or "") if "hunter" in trail else line
    if key=="gather":
        route=trail["route"]
        c.setdefault("gathered",[]).append(route["edge"])
        if route["kind"]==0:
            c["tonics"]=c.get("tonics",1)+1
            return "You brew a rosehip tonic."
        c["oreFound"]=c.get("oreFound",0)+1
        return "A shard of workable metal goes into your pack."
    if key=="slip":
        del c["trail"]
        return "You duck into the reeds. The hunter loses the trail."
    if key=="waittrail":
        return vault.patrol(c) or "Boots scrape across the yard."
    if key=="challenge" or trail.get("foe"):
        if key=="challenge":
            reveal(c,True)
        return vault.resolve(c,key)
    if key=="survey":
        reveal(c,True)
        return "You climb to a vantage point and trace the paths by lantern light."
    if key.startswith("tile"):
        trail["at"] = ord(key[-1])-97
        reveal(c)
        return vault.patrol(c)
    if key == "salvage":
        trail["empty"] = True
        c.setdefault("searched", []).append(trail["site"])
        c["tonics"] = c.get("tonics", 1) + 1
        return "One sealed tonic tucked into the straw. Added to your pack."
    if key == "backtrack" and not trail["inside"]:
        del c["trail"]
        return "You rejoin the river road."
    trail["inside"] = key == "enter"
    set_floor(trail,c)
    trail["at"] = 22 if trail["inside"] else trail["board"]["target"]
    reveal(c)
    return vault.patrol(c) or ("A cold hearth. A sweet smell beneath the dust." if trail["inside"] else "Back in the yard.")


def set_floor(trail,c=None):
    seed=trail["seed"]
    if trail.get("depth"):
        seed+=f'/vault/{trail["depth"]}'
    board = floor(seed, trail["inside"])
    board["blocked"] = {str(n): p for n,p in board["blocked"].items()}
    works=(c or {}).get("earthworks",{}).get(floor_id(trail))
    if works is not None and str(works) in board["blocked"]:
        del board["blocked"][str(works)]
        board["works"]=works
    trail["board"] = board


def options(c):
    if c.get("ending"):
        return {}
    if c.get("fighting"):
        return battle_options(c)
    if c.get("trail"):
        return trail_options(c)
    place=c.get("place","quay")
    if place=="chapel" and c.get("below"):
        return landing_options(c)
    moves={k:PLACES[k][0] for k in EXITS[place]}
    if place!="chapel":
        moves["explore"]="Explore the outskirts"
    if place=="chapel" and c["campaign"]["law"]=="Sanctuary" and not c.get("blessed"):
        moves["pray"]="Ring the bell · gain 3 HP once"
    if place=="bridge":
        moves["fight"]="Challenge the collector · lethal combat"+(" · alerted +2 HP" if c.get("alarm") else "")
    if place=="chapel":
        if not c.get("verse"):
            moves["readbook"]="Read the bell keeper’s book"
        elif not c.get("passage"):
            moves.update(sun="Ring Sun",reed="Ring Reed",moon="Ring Moon")
        else:
            moves["descend"]="Descend through the hatch"
    if place=="chapel" and not c.get("proof"):
        moves["search"]="Lift the stone · find the missing names"
    if place=="ferry":
        if not c.get("bond"):
            moves.update(listen="Hear Iona’s story",pressure="Demand her key · lose Iona’s trust")
        elif c["bond"]>0 and not c.get("joined"):
            moves["promise"]="Promise to find her brother · recruit Iona"
        if c.get("joined") and c.get("proof") and not c.get("confided"):
            moves["confide"]="Show Iona her brother’s signature · earn loyalty"
    if place=="bridge" and c.get("joined") and not c.get("proof"):
        moves["signal"]="Trust Iona’s ferry signal · evacuate the bank"
    if place=="bridge" and c.get("stolen"):
        moves["unlock"]="Open the sluice · the ferry house will flood"
    if place=="bridge" and c.get("proof"):
        moves["testify"]="Read the names aloud · free the twelve"
    return moves



CALLINGS=("Vanguard","Scout","Warden")
TALENTS={
    "heart":(0,None,"Stout heart · +2 maximum HP"),
    "iron":(0,"heart","Iron skin · −1 incoming trail damage"),
    "aim":(1,None,"Steady aim · +1 trail attack"),
    "edge":(1,"aim","Keen edge · +1 on successful bridge strikes"),
    "herbs":(2,None,"Field medicine · tonics restore 2 more HP"),
    "ward":(2,"herbs","Stone ward · +2 protection when bracing"),
}


def growth(c,locked=False):
    # Derive credit from unique milestones, including those in older checkpoints.
    xp=sum(weight*len(set(c.get(k,[]))) for k,weight in
           (("searched",100),("keys",100),("crowns",200),("cleared",100)))
    xp+=100*len(c.get("favors",{}))
    xp+=50*sum(bool(c.get(k)) for k in ("joined","proof","ledger","gate"))
    learned=c.get("learned",[])
    level=1+min(4,xp//100)
    points=level-1-len(learned)
    paths={c["role"]}|{TALENTS[k][0] for k in learned}
    can=points>0 and not (locked or c.get("dead") or c.get("ending") or c.get("fighting") or c.get("trail",{}).get("foe"))
    tracks=[]
    for i,name in enumerate(CALLINGS):
        nodes=[]
        for key,(role,prior,label) in TALENTS.items():
            if i!=role:
                continue
            allowed=(i in paths or len(paths)<2) and (not prior or prior in learned)
            nodes.append(dict(key=key,label=label,known=key in learned,
                              buy=bool(can and allowed and key not in learned)))
        tracks.append(dict(name=name,active=i in paths,nodes=nodes))
    return dict(xp=xp,level=level,points=points,tracks=tracks)


def train(c,key):
    if not any(n["key"]==key and n["buy"] for path in growth(c)["tracks"] for n in path["nodes"]):
        raise ValueError("Unavailable talent")
    c.setdefault("learned",[]).append(key)
    if key=="heart":
        c["hp"]+=2
    return TALENTS[key][2]

RECIPES={
    "temper":"Temper · rare (+1 attack)",
    "hollow":"Hollow grind · epic (+1 more attack)",
    "basket":"Basket hilt · epic (−1 trail damage)",
}


def forge(c,locked=False):
    # Each site has a single cache and three unique possible victories.
    total=sum(len(set(c.get(k,[])))*n for k,n in
              (("searched",1),("cleared",1),("keys",2),("crowns",3)))
    marks=c.get("marks",[])
    left=total+len(c.get("favors",{}))+c.get("oreFound",0)-sum(1 if m=="temper" else 2 for m in marks)
    left-=c.get("trail",{}).get("drop",{}).get("count",0)
    choices={}
    if not (locked or c.get("dead") or c.get("ending") or c.get("fighting") or c.get("trail",{}).get("foe")):
        if not marks and left>=1:
            choices={"temper":RECIPES["temper"]+" · 1 shard"}
        if marks==["temper"] and left>=2:
            choices={k:RECIPES[k]+" · 2 shards" for k in ("hollow","basket")}
    return dict(left=left,recipes=choices,rank=("Common","Rare","Epic")[len(marks)])


GEAR = {
    "blade": ("Reed knife", "+1 damage on a successful strike"),
    "fang": ("River fang", "+2 damage on a successful hit"),
    "shield": ("Oak buckler", "+2 when bracing · −1 damage on trails"),
    "tonic": ("Rosehip tonic", "Recover up to 4 HP outside battle"),
}


def kit(c, locked=False):
    locked = locked or c.get("trail",{}).get("foe") or c.get("dead") or c.get("ending") or c.get("fighting")
    items = []
    for key, (name, effect) in GEAR.items():
        if key=="fang" and not c.get("crowns"):
            continue
        if key=="blade":
            marks=c.get("marks",[])
            name=forge(c)["rank"]+" · "+("Guarded " if "basket" in marks else "Keen " if "hollow" in marks else "")+name
            effect=f"+{knife(c)} damage"+(" · −1 incoming trail damage" if "basket" in marks else "")
        if key=="tonic" and "herbs" in c.get("learned",[]):
            effect="Recover up to 6 HP outside battle"
        worn = key == c.get("worn")
        action = "stow" if worn else key
        count = 1
        if key == "tonic":
            count = c.get("tonics", 1)
            if not count or c["hp"] >= max_health(c):
                action = None
        items.append(dict(key=key, name=name, effect=effect, count=count, worn=worn,
                          action=None if locked else action))
    return items


def max_health(c):
    return 10 + 2*("heart" in c.get("learned",[])) + 4 * (c["role"] == 0) + 3 * bool(c.get("blessed"))


def use_item(c, key):
    if key == "tonic":
        gain = min(6 if "herbs" in c.get("learned",[]) else 4, max_health(c) - c["hp"])
        c.update(hp=c["hp"] + gain, tonics=c.get("tonics", 1) - 1)
        return f"The bitter draught restores {gain} HP."
    if key == "stow":
        return GEAR[c.pop("worn")][0] + " stowed."
    c["worn"] = key
    return GEAR[key][0] + " equipped."


def describe(data,view,seat):
    place=data.get("place","quay")
    available={} if seat or view["phase"]!=0 else options(data)
    if seat and view["phase"]==0 and data.get("trail"):
        import vault
        available=vault.orders(data)
    if seat and data.get("fighting") and not data.get("aid"):
        available={"assist":"Distract the collector · +2 damage this round"}
    if seat and view["phase"]==0 and data.get("below") and not (data.get("gate") or data.get("braced") or data.get("ending")):
        available={"bracegate":"Hold the ratchet for the lead"}
    title,text=PLACES[place]
    if place=="ferry" and data.get("bond"):
        text="The stove has gone cold. Iona has taken the key." if data.get("joined") else (
            "A bolt slides into place behind the door." if data["bond"]<0 else "Iona studies your face. The soup simmers behind her.")
    if place=="chapel" and data.get("proof"):
        text="Only the pale outline of the manifest remains in the dust."
    if place=="chapel" and data.get("below"):
        title="The hidden landing"
        text="The last boat waits. A rusted winch controls the water gate."
        if data.get("gate"):
            text="The gate is open. The boat can slip beneath the bridge before the guard turns."
        elif data.get("braced"):
            text="Your ally has secured the ratchet. The winch is safe to turn."
    elif place=="chapel" and data.get("passage"):
        text="A staircase spirals down beneath the bell ropes."
    if data.get("fighting"):
        text="A hook whistles past the rail. Choose your footing."
    return dict(visible_chapter(data),growth=growth(data,seat or view["phase"]!=0),forge=forge(data,seat or view["phase"]!=0),gear=kit(data,seat or view["phase"]!=0),place=place,title=title,text=data.get("ending") or text,
                options={"story_"+k:v for k,v in available.items()})


def advance(c,action,world="",site=0):
    key=action.removeprefix("story_")
    if key in forge(c)["recipes"]:
        c.setdefault("marks",[]).append(key)
        line=RECIPES[key]
    elif key in TALENTS:
        line=train(c,key)
    elif any(item["action"] == key for item in kit(c)):
        line = use_item(c, key)
    elif key not in options(c):
        raise ValueError("Unavailable story move")
    elif key=="explore" or c.get("trail"):
        line = travel(c, key, world, site)
        if line is None:
            return
    elif key=="readbook":
        c["verse"]=VERSES[c["region"]]
        line="Three pulls open the passage. A wrong sequence alerts the collector (+2 HP in battle)."
    elif key in ("sun","reed","moon"):
        line=ring(c,key)
    elif key=="descend":
        c["below"]=True
        line="Wet steps lead to a boat. Twelve empty seats, twelve folded blankets."
    elif key=="ascend":
        c["below"]=False
        line="The river falls quiet behind you."
    elif key=="chest":
        c["ledger"]=True
        line="A payoff ledger lists twelve bribes. Match it to the signed manifest under the chapel stone to convict the collector."
    elif key=="winch":
        loss=0 if c.get("braced") or c.get("joined") else min(2,c["hp"]-1)
        c.update(hp=c["hp"]-loss,gate=True)
        line=f"The gate lifts. You lose {loss} HP." if loss else "The chain catches. The water gate rises without injury."
    elif key in ("rescue","arrest"):
        line=("The watch compares the signatures. The collector is still counting coins when they close the irons. All twelve come home."
              if key=="arrest" else "Your oars clear the arch as the lantern goes out. All twelve return. The collector slips away.")
        if c.get("joined"):
            c["bond"]+=1
            line+=" Iona takes the stern. Her brother, finally, takes the bow."
        c.update(ending=line,verdict=key)
    elif key=="pray":
        c.update(blessed=True,hp=c["hp"]+3)
        line="A lower note answers from the deep. Warmth returns to your fingers."
    elif key=="fight":
        faster=c["role"]==1 or c["trait"]=="Watchful"
        c.update(fighting=True,enemy=12+c["risk"]*3+2*int(c.get("alarm",False))+(3 if c["campaign"]["law"]=="Blood toll" else 0),lane=1,round=2 if faster else 1,
                 charges=c.get("charges",2),aid=False)
        line="You spot the opening sweep and seize initiative." if faster else "He swings first. Get clear of the center."
    elif c.get("fighting"):
        line=fight(c,key)
    elif key in PLACES:
        c["place"]=key
        line=PLACES[key][0]
    elif key=="search":
        c["proof"]=True
        line="You find the real manifest. The collector signed for all twelve fares last night."
    elif key=="listen":
        c["bond"]=2 if c["trait"]=="Patient" else 1
        line="“I taught him to swim. Why do I keep thinking that ought to count for something?” Iona puts down the key."
    elif key=="pressure":
        c.update(bond=-1,stolen=True)
        line="“Take it. But when the gate opens, remember whose house is downstream.” Iona bolts the door behind you."
    elif key=="promise":
        c.update(joined=True,bond=c["bond"]+1)
        line="Iona shoulders a coil of rope. “Then we go together. You’ll need me on that bridge.”"
    elif key=="confide":
        c.update(confided=True,bond=c["bond"]+1)
        line="“That flourish on the R. It’s his.” She ties a safety line to your belt. She will pull you back once if you fall."
    elif key=="signal":
        line="Two long whistles and one short. A boat pushes out through the reeds. Iona’s brother is at the oars. The collector slips away."
        c.update(ending=line,bond=c["bond"]+1)
    elif key=="unlock":
        line="The sluice lifts. Twelve passengers escape. Downriver, the ferry house roof spins slowly in the foam."
        c.update(ending=line,bond=-2)
    elif key=="testify":
        line="A voice answers each name. The collector drops his hook. Twelve soaked passengers cross in silence."
        if c.get("joined"):
            line+=" Iona and her brother are the last to leave."
            c["bond"]+=1
        c["ending"]=line
    else:
        raise ValueError
    if key in PLACES and c["campaign"]["law"]=="Rising water" and not c.get("flooded"):
        c["tide"]=c.get("tide",0)+1
        if c["tide"]>=6:
            c.update(flooded=True,hp=max(1,c["hp"]-3))
            line+=" · The quay floods. You lose up to 3 HP."
    if c.get("ending") and not c.get("dead"):
        c["fulfilled"]=(key!="unlock",key in ("testify","arrest"),bool(c.get("joined")))[VOWS.index(c["vow"])]
    c["log"]=(c["log"]+[line])[-8:]


def telegraph(c):
    return ("sweep","hook","volley")[(c["round"]-1)%3]


def knife(c):
    return 1+sum(m in ("temper","hollow") for m in c.get("marks",[]))


def weapon_bonus(c):
    return {"blade":knife(c), "fang":2}.get(c.get("worn"),0)


def brace_power(c):
    return 4+2*(c.get("worn")=="shield")+2*("ward" in c.get("learned",[]))


def battle_options(c):
    hit = 4 + weapon_bonus(c) + ("edge" in c.get("learned",[]))
    guard = brace_power(c)
    moves={"strike":f"Strike · d20 ≥ 7 for {hit} damage","brace":f"Brace · prevent {guard} damage",
           "retreat":"Retreat · lose battle progress"}
    if c["lane"]>0:
        moves["left"]="← Step left"
    if c["lane"]<2:
        moves["right"]="Step right →"
    if c["charges"]:
        moves["skill"]=("Shield bash · 4 damage + guard","Quick shot · 6 damage","Ward · heal 5 + guard")[c["role"]]
    if c["lane"]==2 and not c.get("trap"):
        moves["drop"]="Cut the cargo net · 5 damage + stun once"
    return moves


def fight(c,key):
    import secrets
    if key=="retreat":
        c.update(fighting=False,place="quay",aid=False)
        return "The collector regains the span. Your wounds remain."
    intent=telegraph(c)
    damage=block=0
    roll=""
    if key=="left":
        c["lane"]-=1
    elif key=="right":
        c["lane"]+=1
    elif key=="brace":
        block=brace_power(c)
    elif key=="strike":
        die=secrets.randbelow(20)+1
        roll=f"d20 {die} vs 7. "
        damage=8 if die==20 else 4 if die>=7 else 0
        if damage:
            damage+=weapon_bonus(c) + ("edge" in c.get("learned",[]))
    elif key=="skill":
        c["charges"]-=1
        damage=(4,6,0)[c["role"]]
        block=(4,0,4)[c["role"]]
        if c["role"]==2:
            c["hp"]=max(c["hp"],min(10,c["hp"]+5))
    elif key=="drop":
        c["trap"]=True
        damage,block=5,99
    if c.get("aid"):
        damage+=2
        c["aid"]=False
    c["enemy"]=max(0,c["enemy"]-damage)
    if not c["enemy"]:
        c.update(fighting=False,ending="The hook hits the planks. The toll is broken. Twelve passengers make it home.")
        return roll+f"{damage} damage. The collector falls."
    exposed={"sweep":c["lane"]==1,"hook":c["lane"]!=1,"volley":c["lane"]!=0}[intent]
    loss=max(0,4+c["risk"]-block) if exposed else 0
    c["hp"]=max(0,c["hp"]-loss)
    line=roll+f"You deal {damage}. The {intent} deals {loss}."
    if not c["hp"]:
        if c.get("confided") and not c.get("rescued"):
            c.update(hp=3,rescued=True)
            line+=" Iona hauls you back. The rope breaks."
        else:
            c.update(fighting=False,dead=True,ending="You died at the bridge. The toll stands. Restore an earlier checkpoint in Party or start a new expedition.")
    c["round"]+=1
    return line


BIOMES=("Copperwood","Salt fen","Ash ridge")


def routes(c,view,world):
    if view["phase"] or any(c.get(k) for k in ("trail","fighting","ending","dead","below")):
        return {}
    links={}
    origin=view["camp"]
    for dest,title in enumerate(view["towns"]):
        if not (view["roads"][origin] & (1<<dest)) or str(dest+1) not in view["legal"]:
            continue
        a,b=sorted((origin,dest))
        edge=f"{a}-{b}"
        kind=(a+b+c["region"]+sum(world.encode()))%3
        links["story_road"+chr(97+dest)]=dict(dest=dest,name=title,edge=edge,
            biome=BIOMES[kind],kind=kind,cost=view["costs"][dest])
    return links


def depart(c,view,world,action):
    route=routes(c,view,world).get(action)
    if not route:
        raise ValueError("Road unavailable")
    seed=f'{world}/wild/{route["edge"]}'
    t=c["trail"]=dict(seed=seed,site=view["camp"],inside=False,at=22,empty=False,route=route)
    set_floor(t)
    trees=((6,7,6),(5,7,8),(8,8,6))[route["kind"]]
    for i,n in enumerate(t["board"]["blocked"]):
        t["board"]["blocked"][n]=trees[i%3]
    reveal(c)
    c["log"]=(c["log"]+[("A canopy of copper leaves muffles the road.",
        "White reeds bend around a line of drowned wells.",
        "Ash hisses across the fallen arches.")[route["kind"]]])[-8:]
