"""Score recorded, synthetic narration replies without a network connection."""
import argparse
import json
from collections import defaultdict
from bridge import valid_line

SCENES = {
    "betrayal": ("SPEAK Senna Estranged Trust -3. Day 14 Senna was betrayed", ["oath","promise","trust","betray"]),
    "marriage": ("SPEAK Oren Married Trust 3. Day 9 exchanged vows", ["vow","love","home","together"]),
    "vault": ("PITCH 2 Clear a new vault for the keepers. Day 4", ["vault","keeper","stair"]),
    "delivery": ("PITCH 3 Deliver three ore to rebuild the road. Day 6", ["ore","road","iron"]),
}


def evaluate(rows):
    scores = defaultdict(dict)
    for row in rows:
        name, case, reply = row["profile"], row["case"], row["reply"]
        if case in scores[name]:
            raise ValueError("Duplicate case")
        facts, cues = SCENES[case]
        accepted = valid_line(facts, reply)
        scores[name][case] = (accepted, accepted and any(c in reply.lower() for c in cues))
    return {name: {"cases": len(cases), "accepted": sum(x[0] for x in cases.values()),
                   "cue_matches": sum(x[1] for x in cases.values()), "missing": sorted(set(SCENES)-cases.keys())}
            for name, cases in scores.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("jsonl")
    args = parser.parse_args()
    with open(args.jsonl, encoding="utf-8") as f:
        print(json.dumps(evaluate(json.loads(line) for line in f if line.strip()), indent=2))
