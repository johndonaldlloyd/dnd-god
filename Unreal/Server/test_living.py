import unittest
from regions import routine


class Routine(unittest.TestCase):
    def test_rotation_and_priorities(self):
        town = dict(id=1, food=10, danger=0, trust=0, decision=None)
        self.assertEqual({routine(town, day, 6)["stop"] for day in range(4)}, set(range(4)))
        self.assertEqual(routine(town, 1, 6), routine(town, 0, 5))
        town.update(decision="share")
        self.assertIn("Feeding", routine(town, 1, 6)["task"])
        for key, value, word in [("food", 1, "Rationing"), ("trust", -1, "Locking"), ("danger", 7, "Barricading")]:
            town[key] = value
            self.assertIn(word, routine(town, 1, 6)["task"])


class Layout(unittest.TestCase):
    def test_reachable_and_repeatable(self):
        from chapter import floor, connected
        for seed in range(200):
            for interior in (True, False):
                board = floor(seed, interior)
                self.assertEqual(board, floor(seed, interior))
                reached = connected(board["blocked"])
                self.assertIn(board["target"], reached)
                self.assertEqual(len(reached)+len(board["blocked"]), 25)


class Enemy(unittest.TestCase):
    def test_crossfire(self):
        import vault
        t=dict(at=22,site=0,board=dict(blocked={},target=1),depth=2)
        c=dict(trail=t,hp=40)
        vault.start(t)
        vault.resolve(c,"shoot")
        self.assertEqual(t["foe"]["marked"],22)
        vault.resolve(c,"shoot")
        self.assertIn("support",t["foe"])
        vault.resolve(c,"disrupt")
        self.assertNotIn("support",t["foe"])
        self.assertTrue(t["foe"]["called"])


class Requests(unittest.TestCase):
    def test_local_need_is_frozen_until_release(self):
        import regions
        local=dict(id=1,name="Haven",resident="Oren",trust=0,danger=4,food=5)
        c={"log":[]}
        self.assertEqual(regions.commission(c,local)["task"],"cleared")
        regions.respond(c,local,"pledgecleared")
        local["danger"]=0
        self.assertEqual(regions.commission(c,local)["task"],"cleared")
        regions.respond(c,local,"releasejob")
        self.assertEqual(regions.commission(c,local)["task"],"searched")
        local.update(trust=2,food=15)
        self.assertEqual(regions.commission(c,local)["task"],"keys")
        with self.assertRaises(ValueError):
            regions.respond(c,local,"pledgesearched")

    def test_paths_require_training_and_limit_classes(self):
        import chapter
        c=dict(role=0,hp=14,crowns=[1,2])
        with self.assertRaises(ValueError):
            chapter.train(c,"edge")
        chapter.train(c,"aim")
        with self.assertRaises(ValueError):
            chapter.train(c,"herbs")
        for k in ("edge","heart","iron"):
            chapter.train(c,k)
        self.assertEqual(chapter.growth(c)["points"],0)

class Pursuit(unittest.TestCase):
    def test_detour_and_interception(self):
        import vault
        t=dict(board=dict(blocked={"1":3}),hunter=0,at=2,site=0,empty=True,inside=False)
        self.assertEqual(vault.pursuit(t),dict(distance=4,next=5))
        for expected in (5,6,7):
            vault.patrol(dict(trail=t))
            self.assertEqual(t["hunter"],expected)
        self.assertIsNone(vault.pursuit(t)["next"])
        self.assertEqual(set(vault.choices(dict(trail=t),{})),{"challenge","slip"})

    def test_no_walk_through_hunter(self):
        import vault
        t=dict(board=dict(blocked={str(n):3 for n in range(5,25)}),hunter=2,at=0,site=0,inside=False,pursuitVersion=1)
        moves=vault.choices(dict(trail=t),dict(tileb="Walk",tiled="Walk"))
        self.assertNotIn("tiled",moves)
        self.assertIn("corner",moves["tileb"])
