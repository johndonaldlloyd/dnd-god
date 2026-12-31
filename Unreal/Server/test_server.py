import os
import secrets
import tempfile
from aiohttp.test_utils import AioHTTPTestCase
from server import app


class Multiplayer(AioHTTPTestCase):
    async def get_application(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        return app(os.getenv("TEST_DATABASE_URL",tmp.name+"/net.sqlite"))

    async def call(self, token, op, status=200, **params):
        self.client.session.cookie_jar.clear()
        response = await self.client.post("/api", json=dict(op=op,**params),
            headers={"X-Stillwater":"1"},cookies={"seat":token})
        self.assertEqual(response.status,status)
        if status==200:
            return await response.json(), response.cookies.get("seat")

    async def test_two_seats(self):
        await self.call("", "list", 401)
        _, lead = await self.call("", "register")
        account, guest = await self.call("", "register")
        l, g = lead.value, guest.value
        w,_ = await self.call(l,"create",name="Sable",choices=[0,1,0,0,0,1])
        await self.call(g,"read",403,**w)
        invite,_ = await self.call(l,"invite",**w)
        await self.call(g,"join",**invite)
        await self.call(g,"join",403,**invite)
        await self.call(g,"invite",403,**w)
        await self.call(g,"move",400,**w,action="2",nonce=secrets.token_hex(16),version=1)
        await self.call(l,"move",**w,action="2",nonce=secrets.token_hex(16),version=1)
        await self.call(l,"move",409,**w,action="2",nonce=secrets.token_hex(16),version=1)
        await self.call(g,"logout")
        await self.call(g,"read",401,**w)
        _, new = await self.call("", "login",**account)
        state,_ = await self.call(new.value,"read",**w)
        self.assertEqual((state["seat"],state["position"]),(1,1))
        await self.call(new.value,"move",**w,action="leave",nonce=secrets.token_hex(16),version=2)
        await self.call(new.value,"read",403,**w)
        state,_ = await self.call(l,"read",**w)
        self.assertFalse(state["paired"])

    async def test_reject_foreign_origin(self):
        response = await self.client.post("/api", json={"op":"register"},
            headers={"X-Stillwater":"1","Origin":"https://wrong.invalid"})
        self.assertEqual(response.status,403)

    async def test_narration_is_read_only(self):
        from unittest.mock import patch
        from narrator import Director
        _, lead=await self.call("", "register")
        token=lead.value
        w,_=await self.call(token,"create",name="Sable",choices=[0,1,0,0,0,1])
        v,_=await self.call(token,"read",**w)
        result,_=await self.call(token,"narrate",**w,model="offline",version=0)
        self.assertEqual(result["source"],"offline")
        self.assertEqual(v,(await self.call(token,"read",**w))[0])
        await self.call(token,"narrate",409,**w,model="offline",version=1)
        await self.call(token,"narrate",400,**w,model="invalid profile!",version=0)
        spec=dict(endpoint="http://localhost/model",model="mock",format="chat")
        director=Director({"first":spec,"second":spec})
        with patch("Narration.bridge.infer",side_effect=["2","0","award gold"]):
            self.assertEqual(director.tell(v,"first")["source"],"first")
            self.assertEqual(director.tell(v,"second")["source"],"second")
            director.worker.cache.clear()
            self.assertEqual(director.tell(v,"first")["source"],"offline")

    async def test_old_tab_cannot_act(self):
        response=await self.client.post("/api",json=dict(op="register"),
            headers={"X-Stillwater":"1","X-Revision":"stale"})
        self.assertEqual(response.status,412)

    async def test_story_confirmation(self):
        _,lead=await self.call("","register")
        key=lead.value
        w,_=await self.call(key,"create",name="Sable",choices=[0,1,0,0,0,1],draft={"title":"Mist"})
        suggestion,_=await self.call(key,"ask",version=0,question="Visit the chapel",**w)
        self.assertEqual(suggestion["key"],"story_chapel")
        await self.call(key,"move",version=0,nonce=secrets.token_hex(16),action=suggestion["key"],**w)
        await self.call(key,"ask",409,version=0,question="Visit the chapel",**w)
        result,_=await self.call(key,"read",**w)
        self.assertIn("story_search",result["chapter"]["options"])
        self.assertEqual(result["chapter"]["campaign"]["title"],"Mist")
