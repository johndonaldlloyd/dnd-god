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

    def test_lethal(self):
        for key in ["bridge","fight"]:
            self.step("story_"+key)
        with self.assertRaises(Conflict):
            self.step("share")
        from unittest.mock import patch
        with patch("secrets.randbelow",return_value=0):
            for _ in range(3):
                c=self.step("story_strike")
        self.assertTrue(c["dead"])
        with self.assertRaises(Conflict):
            self.step("2")
        self.assertFalse(self.step("restore 1").get("dead"))

    def test_combat(self):
        for key in ["bridge","fight","skill","right","drop","skill"]:
            c=self.step("story_"+key)
        self.assertTrue(c["ending"])

    def test_guest_assist(self):
        with self.db.transaction() as sql:
            sql("UPDATE worlds SET guest=? WHERE id=?",self.guest,self.world)
        self.step("story_bridge")
        self.step("story_fight")
        self.db.change(self.guest,self.world,2,"guest","story_assist")
        with self.assertRaises(PermissionError):
            self.db.change(self.guest,self.world,3,"again","story_assist")
        c=self.step("story_skill")
        self.assertEqual(c["enemy"],7)
        self.assertFalse(c["aid"])

    def test_world_rule(self):
        cmd="new 42 0 1 0 0 0 1 Sable"
        for invalid in [{"tone":-1},{"law":True},{"title":[]},{"premise":"x"*401}]:
            with self.assertRaises(ValueError):
                self.db.create(self.owner,cmd,invalid)
        self.world=self.db.create(self.owner,cmd,dict(law=2,title="Rain"))
        for key in ["chapel","quay"]*3:
            c=self.step("story_"+key)
        self.assertEqual(c["campaign"]["title"],"Rain")
        self.assertTrue(c["flooded"])
        self.assertEqual(c["hp"],7)

    def bells(self):
        for key in ["chapel","readbook","sun","reed","moon","descend"]:
            c=self.step("story_"+key)
        return c

    def test_bells_and_evidence(self):
        with self.assertRaises(ValueError):
            self.step("story_descend")
        self.bells()
        self.step("story_chest")
        with self.assertRaises(ValueError):
            self.step("story_arrest")
        self.assertEqual(self.step("story_winch")["hp"],8)
        self.assertEqual(self.step("story_rescue")["verdict"],"rescue")
        self.step("restore 8")
        for key in ["ascend","search","descend","arrest"]:
            c=self.step("story_"+key)
        self.assertEqual(c["verdict"],"arrest")
        self.assertFalse(c["options"])

    def test_alarm_cannot_stack(self):
        for key in ["chapel","readbook"]+["moon"]*6+["bridge","fight"]:
            c=self.step("story_"+key)
        self.assertEqual(c["enemy"],17)

    def test_ratchet(self):
        self.bells()
        with self.db.transaction() as sql:
            sql("UPDATE worlds SET guest=? WHERE id=?",self.guest,self.world)
        with self.assertRaises(PermissionError):
            self.step("story_bracegate")
        self.db.change(self.guest,self.world,6,"brace","story_bracegate")
        with self.assertRaises(PermissionError):
            self.db.change(self.guest,self.world,7,"twice","story_bracegate")
        self.assertEqual(self.step("story_winch")["hp"],10)

    def test_equipment_checkpoints_and_combat(self):
        from unittest.mock import patch
        with self.assertRaises(ValueError):
            self.step("story_tonic")
        self.step("story_shield")
        self.step("story_stow")
        self.step("story_blade")
        self.step("story_bridge")
        self.step("story_fight")
        with self.assertRaises(ValueError):
            self.step("story_shield")
        with patch("secrets.randbelow",return_value=8):
            hit = self.step("story_strike")
        self.assertIn("deal 5",hit["log"][-1])
        self.step("story_brace")
        self.step("story_retreat")
        self.assertEqual(self.step("restore 1")["worn"], "shield")

    def test_outskirts(self):
        def walk(trail):
            self.step("story_tile"+chr(97+trail["board"]["target"]))
        yard = self.step("story_explore")["trail"]
        self.assertIsNone(yard["board"]["target"])
        yard = self.step("story_survey")["trail"]
        with self.assertRaises(ValueError):
            self.step("story_enter")
        with self.assertRaises(Conflict):
            self.step("dawn")
        with self.assertRaises(ValueError):
            self.step("story_tile"+chr(97+int(next(iter(yard["board"]["blocked"])))))
        walk(yard)
        room = self.step("story_enter")["trail"]
        room = self.step("story_survey")["trail"]
        walk(room)
        self.assertEqual(self.step("story_salvage")["tonics"], 2)
        with self.assertRaises(ValueError):
            self.step("story_salvage")
        self.assertEqual(self.step("story_backtrack")["trail"]["board"],yard["board"])
        self.assertNotIn("trail",self.step("story_backtrack"))
        self.assertTrue(self.step("story_explore")["trail"]["empty"])
        self.assertEqual(self.step("restore 5")["trail"],room)

    def test_tonic(self):
        self.bells()
        self.step("story_winch")
        refreshed = self.step("story_tonic")
        self.assertEqual((refreshed["hp"],refreshed["tonics"]), (10,0))
        with self.assertRaises(ValueError):
            self.step("story_tonic")

    def test_hunter(self):
        import vault
        self.step("story_explore")
        self.step("story_survey")
        c = self.step("story_challenge")
        with self.assertRaises(ValueError):
            self.step("story_blade")
        self.assertIn("story_tiler",c["options"])
        c = self.step("story_tiler")
        self.assertEqual(vault.exchange(c,17)[0],5)
        self.assertEqual(c["trail"]["foe"]["marked"],17)
        self.assertEqual(vault.exchange(c,17)[1],2 if 17 in c["trail"]["cover"] else 4)
        self.assertNotIn("foe",self.step("story_escape")["trail"])

    def test_guest_formation(self):
        for key in ("ferry","listen","promise","explore","survey","challenge"):
            self.step("story_"+key)
        with self.db.transaction() as sql:
            sql("UPDATE worlds SET guest=? WHERE id=?",self.guest,self.world)
        self.db.change(self.guest,self.world,6,"help","story_flank")
        for key in ("story_screen","story_shoot"):
            with self.assertRaises(PermissionError):
                self.db.change(self.guest,self.world,7,"again",key)
        c=self.step("story_shoot")
        self.assertEqual(c["trail"]["foe"]["hp"],6)
        self.assertIn("story_screen",c["options"])

    def test_patrol_chases_and_allows_escape(self):
        for key in ("explore","survey","enter","survey"):
            c=self.step("story_"+key)
            if key=="survey":
                self.step("story_tile"+chr(97+c["trail"]["board"]["target"]))
        self.step("story_salvage")
        c=self.step("story_backtrack")
        for _ in range(25):
            if "story_slip" in c["options"]:
                break
            previous=c["trail"]["hunter"]
            c=self.step("story_waittrail")
            self.assertNotEqual(previous,c["trail"]["hunter"])
        self.assertNotIn("trail",self.step("story_slip"))

    def test_depths(self):
        def cross():
            c=self.step("story_survey")
            return self.step("story_tile"+chr(97+c["trail"]["board"]["target"]))
        for key in ("ferry","listen","promise","blade","explore"):
            self.step("story_"+key)
        cross()
        self.step("story_enter")
        cross()
        self.step("story_salvage")
        for depth in (1,2):
            self.step("story_deeper")
            c=cross()
            self.assertEqual(c["trail"]["depth"],depth)
            with self.assertRaises(ValueError):
                self.step("story_deeper")
            self.step("story_challenge")
            if depth==1:
                self.step("story_screen")
            else:
                self.step("story_flank")
            for _ in range(6):
                c=self.step("story_shoot")
                if not c.get("trail",{}).get("foe"):
                    break
            if depth==1:
                self.assertTrue(c["keys"])
                if c["hp"]<10:
                    self.step("story_tonic")
        self.assertEqual(c["crowns"],[0])
        with self.assertRaises(ValueError):
            self.step("story_challenge")
        self.assertEqual(self.step("story_fang")["worn"],"fang")
        for _ in range(4):
            c=self.step("story_backtrack")
        self.assertNotIn("trail",c)

    def test_hunter_death_and_restore(self):
        self.step("story_explore")
        self.step("story_survey")
        self.step("story_challenge")
        with self.db.transaction() as sql:
            import chapter,json
            data=chapter.load(sql,self.world,3)
            data["hp"]=1
            sql("UPDATE chapters SET data=? WHERE world=? AND version=3",json.dumps(data),self.world)
        view=self.step("story_shoot")
        self.assertTrue(view["dead"])
        self.assertFalse(view["options"])
        with self.assertRaises(ValueError):
            self.step("story_tonic")
        self.assertFalse(self.step("restore 2").get("dead"))

    def test_multiclass(self):
        with self.assertRaises(ValueError):
            self.step("story_heart")
        for key in ("explore","survey","enter","survey"):
            c=self.step("story_"+key)
            if key=="survey":
                self.step("story_tile"+chr(97+c["trail"]["board"]["target"]))
        c=self.step("story_salvage")
        self.assertEqual(c["growth"]["points"],1)
        self.assertEqual(self.step("story_heart")["hp"],12)
        with self.assertRaises(ValueError):
            self.step("story_heart")
        self.assertEqual(self.step("restore 7")["growth"]["points"],1)

    def test_forge(self):
        import chapter
        c=chapter.start("new 42 0 1 0 0 0 1 Sable",{})
        c.update(searched=[0,0],keys=[0])
        for key in ("blade","temper","basket"):
            chapter.advance(c,"story_"+key)
        self.assertEqual(chapter.weapon_bonus(c),2)
        self.assertEqual(chapter.forge(c)["left"],0)
        with self.assertRaises(ValueError):
            chapter.advance(c,"story_hollow")

    def test_wild_travel(self):
        view=self.db.read(self.owner,self.world)
        key,route=next(iter(view["wildways"].items()))
        self.step(key)
        with self.assertRaises(Conflict):
            self.step("story_cross")
        c=self.step("story_survey")
        self.step("story_tile"+chr(97+c["trail"]["board"]["target"]))
        self.step("story_gather")
        with self.assertRaises(ValueError):
            self.step("story_gather")
        self.step("story_cross")
        arrival=self.db.read(self.owner,self.world)
        self.assertEqual(arrival["camp"],route["dest"])
        self.assertEqual(arrival["watches"],view["watches"]-route["cost"])

    def test_request_and_rewind(self):
        self.step("take")
        self.step("story_pledgemedicine")
        c=self.step("story_deliverjob")
        self.assertEqual((c["tonics"],c["forge"]["left"],c["growth"]["xp"]),(0,1,100))
        with self.assertRaises(ValueError):
            self.step("story_deliverjob")
        after=self.db.read(self.owner,self.world)
        self.assertEqual(after["nearby"][0]["trust"],-1)
        self.assertIsNone(after["request"])
        c=self.step("restore 2")
        self.assertEqual(c["forge"]["left"],0)
        self.assertEqual(self.db.read(self.owner,self.world)["nearby"][0]["trust"],-2)

class Earthworks(unittest.TestCase):
    def test_local_cover_persists_and_cannot_be_farmed(self):
        import chapter, vault
        c={"region":0}
        chapter.travel(c,"explore","fixture",0)
        t=c["trail"]
        chapter.reveal(c,True)
        cell=int(next(iter(t["board"]["blocked"])))
        action="clear"+chr(97+cell)
        t["at"]=next(i for i in range(25) if str(i) not in t["board"]["blocked"] and vault.near(i,cell))
        self.assertIn(action,chapter.options(c))
        chapter.travel(c,action,"fixture",0)
        self.assertNotIn(str(cell),t["board"]["blocked"])
        self.assertIn(cell,vault.terrain(t)[1])
        self.assertFalse(any(k.startswith("clear") for k in chapter.options(c)))
        chapter.travel(c,"backtrack","fixture",0)
        chapter.travel(c,"explore","fixture",0)
        self.assertEqual(c["trail"]["board"]["works"],cell)
        chapter.travel(c,"backtrack","fixture",0)
        chapter.travel(c,"explore","fixture",1)
        self.assertNotIn("works",c["trail"]["board"])

class Drops(unittest.TestCase):
    def test_shards_are_reserved_until_collected_or_leaving(self):
        import chapter
        for method in ("collect","backtrack"):
            c=chapter.start("new 42 0 1 0 0 0 1 Sable",{})
            chapter.advance(c,"story_explore")
            chapter.advance(c,"story_survey")
            chapter.advance(c,"story_challenge")
            t=c["trail"]
            t["foe"]["hp"]=1
            at=t["foe"]["at"]
            chapter.advance(c,"story_shoot")
            self.assertEqual(t["drop"]["at"],at)
            self.assertEqual(chapter.forge(c)["left"],0)
            chapter.advance(c,"story_"+method)
            self.assertEqual(chapter.forge(c)["left"],1)
            with self.assertRaises(ValueError):
                chapter.advance(c,"story_collect")
            self.assertEqual(chapter.forge(c)["left"],1)
