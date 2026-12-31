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


def options(c):
    if c.get("ending"):
        return {}
    if c.get("fighting"):
        return battle_options(c)
    place=c.get("place","quay")
    moves={k:PLACES[k][0] for k in EXITS[place]}
    if place=="chapel" and c["campaign"]["law"]=="Sanctuary" and not c.get("blessed"):
        moves["pray"]="Ring the bell · gain 3 HP once"
    if place=="bridge":
        moves["fight"]="Challenge the collector · lethal combat"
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


def describe(data,view,seat):
    place=data.get("place","quay")
    available={} if seat or view["phase"]!=0 else options(data)
    if seat and data.get("fighting") and not data.get("aid"):
        available={"assist":"Distract the collector · +2 damage this round"}
    text=PLACES[place][1]
    if place=="ferry" and data.get("bond"):
        text="The stove has gone cold. Iona has taken the key." if data.get("joined") else (
            "A bolt slides into place behind the door." if data["bond"]<0 else "Iona studies your face. The soup simmers behind her.")
    if place=="chapel" and data.get("proof"):
        text="Only the pale outline of the manifest remains in the dust."
    if data.get("fighting"):
        text="A hook whistles past the rail. Choose your footing."
    return dict(data,place=place,title=PLACES[place][0],text=data.get("ending") or text,
                options={"story_"+k:v for k,v in available.items()})


def advance(c,action):
    key=action.removeprefix("story_")
    if key not in options(c):
        raise ValueError("Unavailable story move")
    if key=="pray":
        c.update(blessed=True,hp=c["hp"]+3)
        line="A lower note answers from the deep. Warmth returns to your fingers."
    elif key=="fight":
        faster=c["role"]==1 or c["trait"]=="Watchful"
        c.update(fighting=True,enemy=12+c["risk"]*3+(3 if c["campaign"]["law"]=="Blood toll" else 0),lane=1,round=2 if faster else 1,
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
        c["fulfilled"]=(key!="unlock",key=="testify",bool(c.get("joined")))[VOWS.index(c["vow"])]
    c["log"]=(c["log"]+[line])[-8:]


def telegraph(c):
    return ("sweep","hook","volley")[(c["round"]-1)%3]


def battle_options(c):
    moves={"strike":"Strike · d20 ≥ 7 for 4 damage","brace":"Brace · prevent 4 damage",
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
        block=4
    elif key=="strike":
        die=secrets.randbelow(20)+1
        roll=f"d20 {die} vs 7. "
        damage=8 if die==20 else 4 if die>=7 else 0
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
