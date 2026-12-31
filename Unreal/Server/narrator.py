"""Select grounded narration. No model output can submit an action."""
import json
import os
from pathlib import Path
import sys
import threading

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from Narration.bridge import Worker


def scene(v):
    town=v["nearby"][0]
    job=v["bag"].get("quest") or v["offer"]
    quote=v["council"][0]
    facts=dict(site=town["name"],phase=v["phase"],trust=town["trust"],
               memories=town["history"][-2:],danger=town["danger"],civilian_day=v["society"]["day"],
               last_event=v["society"]["history"][-1:],legal=v["legal"],hp=v.get("hp"),
               decision=v["bag"].get("last"),task=job and job["kind"])
    if v.get("tiles"):
        first=f"The crossing hangs in the balance. {('Lead','Ally','Foe')[v['turn']]} acts next."
    elif v["phase"]==1:
        first="The captain waits. The convoy ledger is in your hands." if v["receipt"] else "The captain waits for your answer."
    elif v["phase"]!=0:
        first=next((line for line in v["lines"] if line),v["towns"][v["camp"]])
    elif job:
        first=("Your promise still stands. " if v["bag"].get("quest") else "Word has reached the road. ")+job["title"]+"."
    else:
        first=f"At {town['name']}, the watch counts {town['food']} provisions."
    memory=f"{town['resident']} remembers your visit. “{v['greeting']}”" if town["history"] else first
    return json.dumps(facts,ensure_ascii=True), [first,memory,f"{quote['name']} says, “{quote['line']}”"]


class Director:
    def __init__(self,profiles=None):
        path=os.getenv("STILLWATER_MODELS")
        if profiles is None:
            profiles=json.loads(Path(path).read_text()) if path else {}
        self.worker=Worker(profiles,100) if profiles else None
        self.names=["offline",*profiles]
        self.lock=threading.Lock()

    def tell(self,view,alias):
        if alias not in self.names:
            raise ValueError("Unknown profile")
        facts,lines=scene(view)
        source="offline"
        index=1 if view["nearby"][0]["history"] and view["phase"]==0 else 0
        if alias!="offline" and self.lock.acquire(blocking=False):
            try:
                response=self.worker.select("\n".join([alias,facts,*lines]))
                if response in ("0","1","2"):
                    source,index=alias,int(response)
            except Exception:
                pass
            finally:
                self.lock.release()
        return dict(source=source,line=lines[index],version=view["version"])
