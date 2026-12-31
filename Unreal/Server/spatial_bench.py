"""Compare individual and grouped civilian updates on the same moving route."""
import time
import settlements as sim


def measure(full):
    view = dict(towns=list(map(str,range(100))),
                roads=[(1<<((i+1)%100))|(1<<((i-1)%100)) for i in range(100)])
    state = sim.found(view,500)
    start = time.perf_counter()
    for day in range(120):
        view["camp"]=day%100
        sim.advance(state,view,1,full=full)
    print("individual" if full else "spatial",round(time.perf_counter()-start,3),"s")
    return state


if __name__=="__main__":
    baseline, grouped = measure(True),measure(False)
    for a,b in zip(baseline["sites"],grouped["sites"]):
        assert list(sim.individuals(a))==list(sim.individuals(b))
        assert (a["food"],a["danger"],a["trained"])==(b["food"],b["danger"],b["trained"])
    print("50,000 residents matched across 100 towns after 120 days")
