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
