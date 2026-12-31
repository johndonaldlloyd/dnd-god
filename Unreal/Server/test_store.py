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
