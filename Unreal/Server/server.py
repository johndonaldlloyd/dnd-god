"""Stillwater local development server. Bind to loopback only."""
import asyncio
import logging
import settlements
import dm
import chapter
from narrator import Director, scene
from chatgpt_link import Accounts, LinkError
import os
import re
import secrets
import time
from pathlib import Path

from aiohttp import web
from store import Conflict, Store, digest

ROOT = Path(__file__).resolve().parent
FILES = {"/": ROOT/"index.html", "/story.js": ROOT/"story.js", "/play.js": ROOT/"play.js", "/play.css": ROOT/"play.css",
         "/river.webp": ROOT/"river.webp", "/heroes.png": ROOT.parent/"Content/Creator/Heroes.png",
         "/worlds.jpg": ROOT.parent/"Content/Creator/Worlds.jpg"}


import runtime3d
if runtime3d.ready():
    FILES["/babylon.js"]=runtime3d.ASSET

for asset in ("landscape.js","world3d.js","homestead.webp","trails.js","portraits.webp","stride.webp","interior.js","chapel.webp","landing.webp","district.js","district.css","district.webp","cast.webp","span.webp"):
    FILES["/"+asset]=ROOT/asset


def field(body, name, pattern):
    value = body.get(name)
    if not isinstance(value, str) or not re.fullmatch(pattern, value):
        raise ValueError(name)
    return value


def dispatch(db, body, cookie):
    op = body.get("op")
    now = int(time.time())
    if op in ("register", "login"):
        token = secrets.token_urlsafe(32)
        with db.transaction() as sql:
            sql("DELETE FROM sessions WHERE expires<=?", now)
            if op=="register":
                key = secrets.token_urlsafe(32)
                actor = secrets.token_hex(12)
                sql("INSERT INTO accounts VALUES(?,?)", actor, digest(key))
            else:
                key = field(body, "key", r"[\w-]{43}")
                row = sql("SELECT id FROM accounts WHERE credential=?", digest(key)).fetchone()
                if not row:
                    raise PermissionError
                actor = row[0]
            sql("INSERT INTO sessions VALUES(?,?,?)", digest(token), actor, now+86400)
        return ({"key":key} if op=="register" else {}), token
    with db.transaction(op=="logout") as sql:
        row = sql("SELECT account FROM sessions WHERE token=? AND expires>?",
                  digest(cookie), now).fetchone()
        if not row:
            raise web.HTTPUnauthorized()
        actor = row[0]
        if op=="identity":
            return actor,None
        if op=="logout":
            sql("DELETE FROM sessions WHERE token=?", digest(cookie))
            return {}, ""
        if op=="read":
            v=body.get("version",-1)
            if type(v)!=int or not -1<=v<=2147483647:
                raise ValueError
            return db.read_in(sql,actor,field(body,"id","[a-f0-9]{24}"),v), None
        if op=="watch":
            world = field(body,"id","[a-f0-9]{24}")
            return db.access(sql,world,actor)[2], None
        if op=="list":
            rows = sql("SELECT id,version,lead FROM worlds WHERE lead=? OR guest=? ORDER BY id",
                       actor, actor)
            return {"worlds":[dict(id=w, version=v, seat=int(a!=actor),
                                   title=chapter.load(sql,w,v)["campaign"]["title"])
                              for w,v,a in rows.fetchall()]}, None
    if op=="create":
        name = field(body,"name","[A-Za-z]{2,12}")
        choices = body.get("choices")
        if not isinstance(choices,list) or len(choices)!=6 or any(
                type(v)!=int or not 0<=v<limit for v,limit in zip(choices,[3,3,3,4,4,3])):
            raise ValueError
        command = "new "+str(secrets.randbelow(2147483646)+1)+" "+" ".join(map(str,choices))+" "+name
        return {"id":db.create(actor,command,body.get("draft"))}, None
    if op=="join":
        invite = digest(field(body,"invite",r"[\w-]{32}"))
        with db.transaction() as sql:
            row = sql("SELECT id,version FROM worlds WHERE invite=? AND lead<>? AND guest IS NULL"+
                      (" FOR UPDATE" if db.pg else ""), invite, actor).fetchone()
            if not row:
                raise PermissionError
            world, version = row
            save, flag = db.checkpoint(sql,world,version)
            if body.get("home"):
                db.bind_hero(sql,actor,world,field(body,"home","[a-f0-9]{24}"))
            sql("UPDATE worlds SET guest=?,invite=NULL WHERE id=?", actor, world)
            db.append(sql, world, version+1, actor, secrets.token_hex(), "join", save, flag)
        return {"id":world}, None
    world = field(body,"id","[a-f0-9]{24}")
    if op=="invite":
        with db.transaction() as sql:
            owner, guest, _ = db.access(sql,world,actor,True)
            if owner!=actor or guest:
                raise PermissionError
            invite = secrets.token_urlsafe(24)
            sql("UPDATE worlds SET invite=? WHERE id=?",digest(invite),world)
        return {"invite":invite}, None
    v = body.get("version",-1)
    if type(v)!=int or v < -1 or v>2147483647:
        raise ValueError
    if op=="move":
        nonce = field(body,"nonce","[a-f0-9]{32}")
        action = field(body,"action","story_[a-z]+|[A-Z1-9]|recruit|warden|steward|buy|sell|dawn|mediate|advance|hold|cautious|accept|resolve|abandon|share|take|clock|leave|restore [0-9]{1,9}")
        return {"version":db.change(actor, world, v, nonce, action)}, None
    raise ValueError


def app(location):
    origin = os.getenv("STILLWATER_ORIGIN")
    if origin and not re.fullmatch(r"https://[A-Za-z0-9.-]+",origin):
        raise ValueError("Expected a single HTTPS origin")

    @web.middleware
    async def private_origin(request, handler):
        if not origin and request.url.host not in ("localhost","127.0.0.1","::1"):
            raise web.HTTPForbidden()
        expected = origin or f"{request.scheme}://{request.host}"
        if request.path!="/auth/callback" and request.headers.get("Origin",expected)!=expected:
            raise web.HTTPForbidden()
        return await handler(request)

    db = Store(location)
    director = Director()
    accounts = Accounts() if not origin and os.getenv("STILLWATER_CHATGPT")=="1" and not os.getenv("CODESPACES") else None
    revision = os.getenv("STILLWATER_REVISION","local")
    if not re.fullmatch(r"local|[a-f0-9]{40}",revision):
        raise ValueError("Invalid build revision")
    limit = asyncio.Semaphore(12)

    listeners = {}

    async def live(request):
        if not request.headers.get("Origin"):
            raise web.HTTPForbidden()
        world = request.match_info["world"]
        cookie = request.cookies.get("seat","")
        async def revision():
            async with limit:
                value, _ = await asyncio.to_thread(dispatch, db, {"op":"watch","id":world}, cookie)
                return value
        try:
            await revision()
        except (PermissionError,ValueError):
            raise web.HTTPForbidden()
        ws = web.WebSocketResponse(heartbeat=20, max_msg_size=256)
        await ws.prepare(request)
        event = asyncio.Event()
        listeners.setdefault(world,set()).add(event)
        event.set()
        async def notify():
            seen = -1
            try:
                while not ws.closed:
                    try:
                        await asyncio.wait_for(event.wait(),30)
                    except asyncio.TimeoutError:
                        pass
                    event.clear()
                    value = await revision()
                    if value!=seen:
                        await ws.send_json({"version":value})
                        seen = value
            except (PermissionError,web.HTTPUnauthorized):
                await ws.close(code=4003)
            except Exception:
                await ws.close(code=1011)
        task = asyncio.create_task(notify())
        try:
            async for _ in ws:
                await ws.close(code=1008)
        finally:
            task.cancel()
            await asyncio.gather(task,return_exceptions=True)
            listeners[world].remove(event)
            if not listeners[world]:
                del listeners[world]
        return ws

    async def api(request):
        if request.headers.get("X-Stillwater")!="1" or request.content_type!="application/json":
            raise web.HTTPForbidden()
        try:
            body = await request.json()
            if not isinstance(body,dict):
                raise ValueError
            if request.headers.get("X-Revision",revision)!=revision:
                raise web.HTTPPreconditionFailed()
            op=body.get("op")
            token=request.cookies.get("seat","")
            async with limit:
                if op=="ask" and not body.get("slug"):
                    current,cookie=await asyncio.to_thread(dispatch,db,dict(op="read",id=body.get("id")),token)
                    if current["version"]!=body.get("version"):
                        raise Conflict
                    value=dm.local(dm.prepare(current,body))
                elif op in ("ask","account","link","finish","models","probe","plan_scene","unlink"):
                    if accounts is None or request.host!="127.0.0.1:8787":
                        raise web.HTTPForbidden()
                    actor,_=await asyncio.to_thread(dispatch,db,dict(op="identity"),token)
                    context=None
                    if op in ("plan_scene","ask"):
                        current,_=await asyncio.to_thread(dispatch,db,dict(op="read",id=body.get("id")),token)
                        if current["version"]!=body.get("version"):
                            raise Conflict
                        context=dm.prepare(current,body) if op=="ask" else scene(current)
                    try:
                        value=await asyncio.to_thread(accounts.run,actor,digest(token),body,context)
                    except LinkError as error:
                        value={"problem":str(error)}
                    except Exception:
                        value={"problem":"ChatGPT connection failed. Check the network and sign in again."}
                    cookie=None
                    if context:
                        latest,_=await asyncio.to_thread(dispatch,db,dict(op="watch",id=current["id"]),token)
                        if latest!=current["version"]:
                            raise Conflict
                elif op=="narrate":
                    current,_=await asyncio.to_thread(dispatch,db,dict(op="read",id=body.get("id")),token)
                    if current["version"]!=body.get("version"):
                        raise Conflict
                    alias=field(body,"model",r"[A-Za-z0-9 ._-]{1,24}")
                    value=await asyncio.to_thread(director.tell,current,alias)
                    latest,cookie=await asyncio.to_thread(dispatch,db,dict(op="watch",id=current["id"]),token)
                    if latest!=current["version"]:
                        raise Conflict
                else:
                    value, cookie = await asyncio.to_thread(dispatch,db,body,token)
                    if op=="read" and value:
                        value["models"]=director.names
        except PermissionError:
            raise web.HTTPForbidden()
        except Conflict:
            raise web.HTTPConflict()
        except ValueError:
            raise web.HTTPBadRequest()
        if body["op"] in ("join","move"):
            world = value.get("id",body.get("id"))
            for event in listeners.get(world,()):
                event.set()
        response = web.json_response(value, headers={"Cache-Control":"no-store"})
        if cookie:
            response.set_cookie("seat",cookie,httponly=True,samesite="Strict",max_age=86400,
                                secure=bool(origin) or request.secure)
        elif cookie=="":
            response.del_cookie("seat")
        return response

    async def static(request):
        if request.path in ("/","/auth/callback"):
            if request.path!="/" and (accounts is None or request.host!="127.0.0.1:8787"):
                raise web.HTTPNotFound()
            html=FILES["/"].read_text().replace("__BUILD__",revision).replace("__LINK__", "yes" if accounts and request.host=="127.0.0.1:8787" else "no")
            return web.Response(text=html,content_type="text/html",headers={"Cache-Control":"no-store","Referrer-Policy":"no-referrer",
                "Content-Security-Policy":"default-src 'self'; frame-ancestors 'none'; base-uri 'none'"})
        return web.FileResponse(FILES[request.path], headers={"Cache-Control":"no-store",
            "Content-Security-Policy":"default-src 'self'; frame-ancestors 'none'; base-uri 'none'"})

    service = web.Application(client_max_size=16384,middlewares=[private_origin])
    async def cleanup(_):
        await asyncio.to_thread(db.close)

    async def clock():
        while True:
            now = int(time.time())
            try:
                for world in await asyncio.to_thread(settlements.due_worlds,db,now):
                    try:
                        if await asyncio.to_thread(settlements.tick,db,world,now):
                            for event in listeners.get(world,()):
                                event.set()
                    except Exception:
                        logging.exception("Failed settlement update for %s",world)
            except Exception:
                logging.exception("Failed clock scan")
            await asyncio.sleep(15)

    async def schedule(_):
        task = asyncio.create_task(clock())
        yield
        task.cancel()
        await asyncio.gather(task,return_exceptions=True)

    service.cleanup_ctx.append(schedule)
    service.on_cleanup.append(cleanup)
    service.router.add_get("/auth/callback",static)
    service.router.add_get("/live/{world}",live)
    service.router.add_post("/api",api)
    for path in FILES:
        service.router.add_get(path,static)
    return service


if __name__=="__main__":
    web.run_app(app(os.getenv("DATABASE_URL",str(ROOT/"worlds.sqlite"))),host="127.0.0.1",port=8787,access_log=None)
