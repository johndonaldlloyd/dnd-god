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
