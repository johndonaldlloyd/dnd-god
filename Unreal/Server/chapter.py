"""Optional, versioned story layer over the native expedition checkpoints."""
import json

SCHEMA=("""CREATE TABLE IF NOT EXISTS chapters(
    world TEXT REFERENCES worlds(id), version INTEGER, data TEXT NOT NULL,
    PRIMARY KEY(world,version))""",)
VOWS=("Shelter the stranded","Expose the toll ring","Bring the missing home")
TRAITS=("Patient","Defiant","Watchful")


def start(command, draft):
    if not isinstance(draft,dict):
        raise ValueError
    vow=draft.get("vow",0)
    trait=draft.get("trait",0)
    if any(type(n)!=int or not 0<=n<3 for n in (vow,trait)):
        raise ValueError
    region,role,kin,past,dye,risk=map(int,command.split()[2:8])
    return dict(schema=1,region=region,role=role,kin=kin,past=past,dye=dye,risk=risk,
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
    place=c.get("place","quay")
    moves={k:PLACES[k][0] for k in EXITS[place]}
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
    return dict(data,place=place,title=PLACES[place][0],text=data.get("ending") or PLACES[place][1],
                options={"story_"+k:v for k,v in available.items()})


def advance(c,action):
    key=action.removeprefix("story_")
    if key not in options(c):
        raise ValueError("Unavailable story move")
    if key in PLACES:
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
    c["log"]=(c["log"]+[line])[-8:]
