import unittest
import dm

class Referee(unittest.TestCase):
    def test_cannot_invent_moves(self):
        ctx=dict(choices={'share':'Share food'})
        self.assertIsNone(dm.parse(ctx,'{"reply":"Hello","key":"restore 1"}')["key"])
        self.assertEqual(dm.parse(ctx,'{"reply":"Hello","key":"share"}')["key"],"share")
        with self.assertRaises(ValueError):
            dm.parse(ctx,'[]')

import os
import tempfile
import secrets
from store import Store,Conflict

class Adventure(unittest.TestCase):
    def setUp(self):
        root=tempfile.TemporaryDirectory()
        self.addCleanup(root.cleanup)
        self.db=Store(os.getenv("TEST_DATABASE_URL",root.name+"/story.sqlite"))
        self.addCleanup(self.db.close)
        self.owner=secrets.token_hex()
        self.guest=secrets.token_hex()
        with self.db.transaction() as sql:
            for actor in [self.owner,self.guest]:
                sql("INSERT INTO accounts VALUES(?,?)",actor,secrets.token_hex())
        self.world=self.db.create(self.owner,"new 42 0 1 0 0 0 1 Sable")

    def step(self,key):
        v=self.db.read(self.owner,self.world)
        self.db.change(self.owner,self.world,v["version"],secrets.token_hex(),key)
        return self.db.read(self.owner,self.world)["chapter"]

    def test_route_and_restore(self):
        with self.assertRaises(ValueError):
            self.step("story_testify")
        for key in ["chapel","search","bridge","testify"]:
            c=self.step("story_"+key)
        self.assertTrue(c["ending"])
        self.assertNotIn("proof",self.step("restore 1"))
        self.assertTrue(self.step("story_search")["proof"])

    def test_permissions(self):
        with self.db.transaction() as sql:
            sql("UPDATE worlds SET guest=? WHERE id=?",self.guest,self.world)
        with self.assertRaises(PermissionError):
            self.db.change(self.guest,self.world,0,"a","story_chapel")
        self.step("story_ferry")
        self.assertEqual(self.db.read(self.guest,self.world)["chapter"]["place"],"ferry")
        with self.assertRaises(Conflict):
            self.db.change(self.owner,self.world,0,"b","story_chapel")

    def test_iona(self):
        for key in ["ferry","listen","promise","bridge","signal"]:
            c=self.step("story_"+key)
        self.assertTrue(c["joined"])
        self.assertGreater(c["bond"],2)
        self.step("restore 1")
        for key in ["pressure","bridge","unlock"]:
            c=self.step("story_"+key)
        self.assertEqual(c["bond"],-2)
