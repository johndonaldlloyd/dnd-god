import unittest
import dm

class Referee(unittest.TestCase):
    def test_cannot_invent_moves(self):
        ctx=dict(choices={'share':'Share food'})
        self.assertIsNone(dm.parse(ctx,'{"reply":"Hello","key":"restore 1"}')["key"])
        self.assertEqual(dm.parse(ctx,'{"reply":"Hello","key":"share"}')["key"],"share")
        with self.assertRaises(ValueError):
            dm.parse(ctx,'[]')
