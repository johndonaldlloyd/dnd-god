import os
import secrets
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor

from store import Store, Conflict


class Recovery(unittest.TestCase):
    def test_race_and_restore(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        path = os.getenv("TEST_DATABASE_URL", tmp.name+"/test.sqlite")
        db = Store(path)
        self.addCleanup(db.close)
        owner = secrets.token_hex()
        with db.transaction() as sql:
            sql("INSERT INTO accounts VALUES(?,?)", owner, secrets.token_hex())
        world = db.create(owner, "new 42 0 1 0 0 0 1 Sable")

        def move(n):
            try:
                return db.change(owner, world, 0, str(n), "2")
            except Conflict:
                return 0

        with ThreadPoolExecutor(4) as pool:
            results = list(pool.map(move, range(4)))
        self.assertEqual(sum(results), 1)
        self.assertEqual(move(results.index(1)), 1)
        reopened = Store(path)
        self.addCleanup(reopened.close)
        self.assertEqual(reopened.read(owner, world)["position"], 1)
        with db.transaction() as sql:
            sql("UPDATE events SET snapshot='bad' WHERE world=? AND version=1", world)
        with self.assertRaises(RuntimeError):
            db.read(owner, world)
        db.change(owner, world, 1, "repair", "restore 0")
        self.assertEqual(db.read(owner, world)["position"], 0)




class NativeJourney(unittest.TestCase):
    def test_guest_aid_across_reloads(self):
        from engine import simulate
        save, view = simulate("new 42 0 1 0 0 0 1 Sable")
        for key in "2569QGRHNXVVVPMAYEUT13337FG23G32T1G42324G53GGQT54":
            prefix = f"step 1 {view['help']} {int(key=='Y')} "
            _, legal = simulate(prefix+"-",save)
            self.assertIn(key,legal["legal"])
            save, view = simulate(prefix+key,save)
        self.assertIn("Day 7 completed Deliver three ore to rebuild the road",view["lines"])

    def test_worker_reuse_and_replacement(self):
        from engine import simulate, workers
        command = "new 42 0 1 0 0 0 1 Sable"
        expected = simulate(command)
        worker = workers.get()
        workers.put(worker)
        simulate("new 17 1 2 2 0 0 1 Finn")
        self.assertEqual(simulate(command), expected)
        self.assertIs(workers.get(), worker)
        worker.kill()
        worker.wait()
        workers.put(worker)
        self.assertEqual(simulate(command), expected)

    def test_passport_survives_replay_and_travel(self):
        from engine import simulate
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        db = Store(os.getenv("TEST_DATABASE_URL",tmp.name+"/pass.sqlite"))
        self.addCleanup(db.close)
        lead, helper = secrets.token_hex(), secrets.token_hex()
        with db.transaction() as sql:
            for actor in (lead,helper):
                sql("INSERT INTO accounts VALUES(?,?)",actor,secrets.token_hex())
        home = db.create(helper,"new 17 1 2 2 0 0 1 Finn")
        for _ in range(2):
            w = db.create(lead,"new 42 0 1 0 0 0 1 Sable")
            with db.transaction() as sql:
                db.bind_hero(sql,helper,w,home)
                sql("UPDATE worlds SET guest=? WHERE id=?",helper,w)
            self.assertEqual(db.read(lead,w)["visitor"],"Finn")
            for i,key in enumerate("2569QGRHNXVVVPMAYE"):
                db.change(helper if key=="Y" else lead,w,i,str(i),key)
            self.assertEqual(db.read(helper,w)["passport"]["credits"],1)
            self.assertEqual(db.read(lead,w)["passport"]["credits"],0)
        self.assertEqual(db.read(helper,home)["passport"]["credits"],1)
        self.assertEqual(db.read(helper,home)["version"],0)
        self.assertEqual(simulate("passport 16 5 1023")[1],
                         dict(level=5,credits=10,banner=1,survival=1))

    def test_offline_watch(self):
        import settlements
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        path = os.getenv("TEST_DATABASE_URL",tmp.name+"/clock.sqlite")
        db = Store(path)
        self.addCleanup(db.close)
        owner,guest = secrets.token_hex(),secrets.token_hex()
        with db.transaction() as sql:
            for actor in (owner,guest):
                sql("INSERT INTO accounts VALUES(?,?)",actor,secrets.token_hex())
        w = db.create(owner,"new 42 0 1 0 0 0 1 Sable")
        with db.transaction() as sql:
            sql("UPDATE worlds SET guest=? WHERE id=?",guest,w)
        with self.assertRaises(PermissionError):
            db.change(guest,w,0,"stop","clock")
        db.change(owner,w,0,"start-watch","clock")
        with db.transaction(False) as sql:
            due = sql("SELECT due FROM settlements WHERE world=?",w).fetchone()[0]
        now = due+30*settlements.PERIOD
        reopened = Store(path)
        self.addCleanup(reopened.close)
        self.assertIn(w,settlements.due_worlds(reopened,now))
        with ThreadPoolExecutor(2) as pool:
            done = list(pool.map(lambda d:settlements.tick(d,w,now),[db,reopened]))
        self.assertEqual(sum(done),1)
        state = db.read(owner,w)
        self.assertEqual((state["version"],state["day"],state["civilians"]["day"]),(2,2,7))
        self.assertEqual(state["legal"],"24")
        db.change(owner,w,2,"pause-watch","clock")
        self.assertFalse(settlements.tick(db,w,now+99999))

    def test_spatial_matches_individuals_after_travel(self):
        import settlements as sim
        view = dict(camp=2,towns=list("abcd"),roads=[2,5,10,4])
        self.assertEqual(sim.priority(view),[2,1,3,0])
        local,reference = sim.found(view,35),sim.found(view,35)
        for day in range(32):
            view["camp"]=day%4
            sim.advance(local,view,1)
            sim.advance(reference,view,1,full=True)
            self.assertEqual(sim.summary(local,view),sim.summary(reference,view))
            for a,b in zip(local["sites"],reference["sites"]):
                self.assertEqual(list(sim.individuals(a)),list(sim.individuals(b)))


class RoadSystems(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.db = Store(os.getenv("TEST_DATABASE_URL",tmp.name+"/roads.sqlite"))
        self.addCleanup(self.db.close)
        self.actor = secrets.token_hex()
        with self.db.transaction() as sql:
            sql("INSERT INTO accounts VALUES(?,?)",self.actor,secrets.token_hex())
        self.world = self.db.create(self.actor,"new 42 0 1 0 0 0 1 Sable")
        self.version = 0

    def move(self,key):
        self.version = self.db.change(self.actor,self.world,self.version,secrets.token_hex(16),key)

    def view(self):
        return self.db.read(self.actor,self.world)

    def test_stream_and_revisit(self):
        self.assertEqual([r["id"] for r in self.view()["nearby"]],[0,1,3])
        self.move("2")
        self.assertNotIn(3,[r["id"] for r in self.view()["nearby"]])
        self.move("1")
        self.assertEqual(self.view()["nearby"][0]["visits"],2)

    def test_witness_and_grudge(self):
        self.move("share")
        self.assertEqual(self.view()["bag"]["rations"],2)
        self.move("2")
        self.assertIn("Nell",self.view()["greeting"])
        self.move("take")
        self.assertEqual(self.view()["nearby"][0]["trust"],-1)
        self.move("1")
        self.assertEqual(self.view()["nearby"][0]["trust"],1)
        with self.assertRaises(ValueError):
            self.move("share")
        self.assertEqual(self.view()["bag"]["rations"],3)
        self.move("restore 0")
        self.assertFalse(any(c["key"]=="share" for c in self.view()["choices"]))

    def test_patrol_changes_live_town_once(self):
        offer=self.view()["offer"]
        self.assertEqual((offer["kind"],offer["dest"]),("patrol",3))
        self.move("accept")
        with self.assertRaises(ValueError):
            self.move("resolve")
        self.move("4")
        self.move("resolve")
        state=self.view()
        self.assertEqual(state["bag"]["seals"],1)
        self.assertEqual(state["nearby"][0]["danger"],0)
        self.assertFalse(state["civilians"]["running"])
        with self.assertRaises(ValueError):
            self.move("resolve")
        self.move("restore 0")
        self.assertIsNone(self.view()["offer"])

    def test_shortage_replaces_patrol(self):
        import settlements,json
        state=settlements.found(self.view())
        state["sites"][1]["food"]=0
        with self.db.transaction() as sql:
            sql("INSERT INTO settlements VALUES(?,0,?)",self.world,json.dumps(state))
        self.assertEqual(self.view()["offer"]["kind"],"relief")
        self.move("accept")
        self.assertEqual(self.view()["bag"]["rations"],2)
        self.move("2")
        self.move("resolve")
        self.assertEqual(self.view()["nearby"][0]["food"],4)

    def test_companions_disagree_and_help_once(self):
        self.move("share")
        self.assertEqual([a["bond"] for a in self.view()["council"]],[1,-1])
        self.move("2")
        self.move("share")
        self.assertTrue(self.view()["bag"]["gift"])
        self.assertEqual(self.view()["bag"]["rations"],2)
        self.move("5")
        self.move("share")
        self.assertEqual(self.view()["bag"]["rations"],1)

    def test_orders_affect_ai_turn(self):
        for key in "2569F":
            self.move(key)
        self.move("hold")
        self.move("E")
        held=self.view()["tiles"]
        self.move("restore 5")
        self.move("advance")
        self.move("E")
        self.assertNotEqual(held,self.view()["tiles"])

    def test_read_cache_keeps_state_private(self):
        from engine import projection
        view=self.view()
        count=projection.cache_info().hits
        view["nodes"].clear()
        self.assertTrue(self.view()["nodes"])
        self.assertGreater(projection.cache_info().hits,count)
        with self.assertRaises(PermissionError):
            self.db.read("outsider",self.world)
        self.move("share")
        self.assertEqual(self.view()["bag"]["rations"],2)

    def test_council_agreement_expires(self):
        self.move("mediate")
        self.assertEqual(self.view()["bag"]["rations"],2)
        with self.assertRaises(ValueError):
            self.move("mediate")
        for day in (1,2):
            self.move("dawn")
            v=self.view()
            self.assertEqual((v["society"]["day"],v["society"]["peace"],v["day"]),(day,2-day,2))
            self.assertNotIn("War",[r["status"] for r in v["society"]["relations"]])

    def test_frontier_transfer(self):
        import settlements,society
        v=self.view()
        state=settlements.found(v)
        c=society.prepare(state,v)
        c["owners"]=[0,2,2,0,1,2,0,1,2]
        state["sites"][0]["food"]=20
        state["sites"][1]["food"]=2
        society.council_day(state,v)
        self.assertEqual(c["owners"][1],0)
        self.assertEqual(society.relation(c["relations"][1]),"War")

    def test_trade_and_price(self):
        initial=self.view()["market"]
        self.move("buy")
        updated=self.view()["market"]
        self.assertGreater(updated["ask"],initial["ask"])
        self.assertEqual(updated["silver"]+updated["coins"],24)
        self.assertEqual(updated["food"],initial["food"]-1)
        self.move("sell")
        v=self.view()
        self.assertEqual(v["bag"]["rations"],3)
        self.assertLess(v["market"]["silver"],12)
        self.assertEqual(v["market"]["food"],initial["food"])

    def test_wartime_embargo(self):
        import society,settlements
        v=self.view()
        v["roads"]=[2,1]+[0]*7
        for score,remaining in ((-4,23),(3,21)):
            state=settlements.found(v)
            state["sites"][0]["food"]=20
            c=society.prepare(state,v)
            c["owners"][:2]=[0,1]
            c["relations"][0]=score
            society.trading_day(state,v)
            self.assertEqual(state["sites"][0]["food"],remaining)
            self.assertEqual(sum(t["market"]["coins"] for t in state["sites"]),108)

    def test_service_and_succession(self):
        import society,settlements
        with self.assertRaises(ValueError):
            self.move("recruit")
        self.move("share")
        self.move("recruit")
        self.move("warden")
        with self.assertRaises(ValueError):
            self.move("steward")
        for i in range(5):
            self.move("dawn")
        v=self.view()
        captain=v["staff"]["local"]
        self.assertEqual((captain["rank"],captain["role"]),("Captain","Warden"))
        with self.db.transaction(False) as sql:
            state=settlements.status(sql,self.world)
        settlements.advance(state,v,115)
        self.assertEqual(state["staff"][0]["generation"],2)
        self.assertFalse(state["staff"][0]["joined"])
        self.assertIn("Retired",state["retired"][0]["log"][-1])
