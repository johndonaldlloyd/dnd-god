"""Disposable HTTP burst benchmark. Uses TEST_DATABASE_URL or a temporary SQLite file."""
import asyncio
import os
import secrets
import tempfile
import time

from aiohttp import ClientSession, DummyCookieJar, TCPConnector
from aiohttp.test_utils import TestServer
from server import app


async def measure(location):
    async with TestServer(app(location)) as server, ClientSession(
            cookie_jar=DummyCookieJar(),connector=TCPConnector(limit=128),
            headers={"X-Stillwater":"1"}) as client:
        async def call(op, token="", **args):
            async with client.post(server.make_url("/api"),cookies={"seat":token},
                                   json=dict(op=op,**args)) as r:
                r.raise_for_status()
                return r.cookies["seat"].value if op=="register" else await r.json()

        accounts = await asyncio.gather(*(call("register") for _ in range(1000)))

        async def pair(i):
            lead, guest = accounts[i:i+2]
            world = await call("create",lead,name="Sable",choices=[0,1,0,0,0,1])
            invite = await call("invite",lead,**world)
            await call("join",guest,**invite)
            return world

        worlds = await asyncio.gather(*(pair(i) for i in range(0,200,2)))
        for size in (10,100,1000):
            async def request(i):
                start = time.monotonic()
                if i<200:
                    view = await call("read",accounts[i],**worlds[i//2])
                    assert view["paired"] and view["seat"]==i%2
                else:
                    assert not (await call("list",accounts[i]))["worlds"]
                return time.monotonic()-start
            start = time.monotonic()
            samples = sorted(await asyncio.gather(*(request(i) for i in range(size))))
            print(size,"accounts",round(time.monotonic()-start,3),"s, p95",
                  round(samples[size*95//100]*1000),"ms including client queue",flush=True)

        async def subscribe(i):
            url = server.make_url("/live/"+worlds[i]["id"])
            ws = await client.ws_connect(url, origin=str(url.origin()),
                headers={"Cookie":"seat="+accounts[2*i+1]})
            assert (await ws.receive_json(timeout=20))["version"]==1
            return ws
        sockets = await asyncio.gather(*(subscribe(i) for i in range(100)))

        async def raid(i):
            w=worlds[i]
            lead,guest=accounts[2*i:2*i+2]
            route = ("ferry listen promise blade explore survey walk enter survey walk salvage "
                     "deeper survey walk challenge screen shoot shoot shoot "
                     "deeper survey walk challenge flank shoot shoot shoot fang "
                     "backtrack backtrack backtrack backtrack").split()
            extended=os.getenv("WILD_LOAD")=="1"
            if extended:
                route.extend(("pledgemedicine deliverjob heart iron aim temper basket blade "
                              "wild survey walk gather cross").split())
            for n,key in enumerate(route,1):
                view=await call("read",lead,**w)
                if key=="wild":
                    op,road=next(iter(view["wildways"].items()))
                    key=op.removeprefix("story_")
                if key=="walk":
                    key="tile"+chr(97+view["chapter"]["trail"]["board"]["target"])
                actor=guest if key in ("screen","flank") else lead
                await call("move",actor,**w,action="story_"+key,version=n,nonce=secrets.token_hex(16))
                assert (await sockets[i].receive_json(timeout=30))["version"]==n+1
                other=await call("read",guest,**w)
                assert other["version"]==n+1
            if extended:
                assert other["camp"]==road["dest"]
                assert other["chapter"]["forge"]["rank"]=="Epic"
                assert other["chapter"]["learned"]==["heart","iron","aim"]
                assert other["chapter"]["favors"]=={"0":"medicine"}
            assert other["chapter"]["worn"]==("blade" if extended else "fang")
            assert other["chapter"]["crowns"]==[0] and "trail" not in other["chapter"]
            await sockets[i].close()
            return len(route)

        if os.getenv("VAULT_LOAD")=="1" or os.getenv("WILD_LOAD")=="1":
            start=time.monotonic()
            counts=await asyncio.gather(*(raid(i) for i in range(100)))
            print(sum(counts),"vault turns across 100 pairs",round(time.monotonic()-start,3),"s")
            return

        async def advance(i):
            w = worlds[i]
            lead, guest = accounts[2*i:2*i+2]
            view = await call("read",lead,**w)
            await call("move",lead,**w,action=view["legal"][0],version=1,nonce=secrets.token_hex(16))
            assert (await sockets[i].receive_json(timeout=30))["version"]==2
            await sockets[i].close()
            assert (await call("read",guest,**w))["version"]==2
        start = time.monotonic()
        await asyncio.gather(*(advance(i) for i in range(100)))
        print("100 read/move/guest sync cycles",round(time.monotonic()-start,3),"s")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as directory:
        asyncio.run(measure(os.getenv("TEST_DATABASE_URL",directory+"/load.sqlite")))
