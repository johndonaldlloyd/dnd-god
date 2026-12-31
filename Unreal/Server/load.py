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
