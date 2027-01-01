"""One writer per world on Postgres. SQLite is for local single-host development."""
import chapter
import regions
import settlements
import hashlib
import json
import secrets
import sqlite3
import time
from contextlib import contextmanager

from engine import simulate

SCHEMA = (
    "CREATE TABLE IF NOT EXISTS accounts(id TEXT PRIMARY KEY, credential TEXT UNIQUE NOT NULL)",
    """CREATE TABLE IF NOT EXISTS sessions(token TEXT PRIMARY KEY, account TEXT NOT NULL
       REFERENCES accounts(id), expires BIGINT NOT NULL)""",
    """CREATE TABLE IF NOT EXISTS worlds(id TEXT PRIMARY KEY, lead TEXT NOT NULL
       REFERENCES accounts(id), guest TEXT REFERENCES accounts(id), invite TEXT UNIQUE,
       version INTEGER NOT NULL, CHECK(lead<>guest))""",
    """CREATE TABLE IF NOT EXISTS events(world TEXT REFERENCES worlds(id), version INTEGER,
       actor TEXT NOT NULL REFERENCES accounts(id), nonce TEXT NOT NULL, action TEXT NOT NULL,
       snapshot TEXT NOT NULL, checksum TEXT NOT NULL, created BIGINT NOT NULL,
       PRIMARY KEY(world,version), UNIQUE(world,actor,nonce))""",
    """CREATE TABLE IF NOT EXISTS visitors(world TEXT PRIMARY KEY REFERENCES worlds(id),
       home TEXT NOT NULL REFERENCES worlds(id), hero TEXT NOT NULL, level INTEGER NOT NULL)""",
    """CREATE TABLE IF NOT EXISTS lessons(account TEXT REFERENCES accounts(id),
       challenge INTEGER CHECK(challenge BETWEEN 1 AND 12), source TEXT REFERENCES worlds(id),
       PRIMARY KEY(account,challenge))""",
    "CREATE INDEX IF NOT EXISTS expiry ON sessions(expires)",
    "CREATE INDEX IF NOT EXISTS owned ON worlds(lead)",
    "CREATE INDEX IF NOT EXISTS visiting ON worlds(guest)",
)


def digest(text):
    return hashlib.sha256(text.encode()).hexdigest()


class Conflict(Exception):
    pass


class Store:
    def __init__(self, location):
        self.location = location
        self.pg = location.startswith(("postgres://", "postgresql://"))
        self.pool = None
        if self.pg:
            from psycopg_pool import ConnectionPool
            self.pool = ConnectionPool(location, min_size=1, max_size=12,
                                       kwargs={"connect_timeout":5}, open=True)
        with self.transaction() as sql:
            for statement in SCHEMA+chapter.SCHEMA+settlements.SCHEMA+regions.SCHEMA:
                sql(statement)

    def close(self):
        if self.pool:
            self.pool.close()

    @contextmanager
    def transaction(self, write=True):
        if self.pg:
            with self.pool.connection(timeout=10) as db:
                if not write:
                    db.execute("SET TRANSACTION ISOLATION LEVEL REPEATABLE READ READ ONLY")
                yield lambda q, *args: db.execute(q.replace("?", "%s"), args)
            return
        db = sqlite3.connect(self.location, timeout=20)
        try:
            db.execute("PRAGMA foreign_keys=ON")
            db.execute("PRAGMA journal_mode=WAL")
            db.execute("BEGIN IMMEDIATE" if write else "BEGIN")
            yield lambda q, *args: db.execute(q, args)
            db.commit()
        finally:
            db.close()

    def append(self, sql, world, version, actor, nonce, action, save, help_flag):
        data = json.dumps([1, save, help_flag])
        sql("INSERT INTO events VALUES(?,?,?,?,?,?,?,?)", world, version, actor,
            nonce, action, data, digest(data), int(time.time()))
        sql("UPDATE worlds SET version=? WHERE id=?", version, world)

    def checkpoint(self, sql, world, version):
        row = sql("SELECT snapshot,checksum FROM events WHERE world=? AND version=?",
                  world, version).fetchone()
        if not row:
            raise ValueError("Missing checkpoint")
        if digest(row[0]) != row[1]:
            raise RuntimeError("Damaged checkpoint")
        schema, save, help_flag = json.loads(row[0])
        if schema != 1:
            raise RuntimeError("Unsupported checkpoint")
        return save, help_flag

    def create(self, actor, command, draft=None):
        world = secrets.token_hex(12)
        save, view = simulate(command)
        with self.transaction() as sql:
            sql("INSERT INTO worlds VALUES(?,?,NULL,NULL,0)", world, actor)
            if draft is not None:
                chapter.save(sql,world,0,chapter.start(command,draft))
            self.append(sql, world, 0, actor, "start", command, save, view["help"])
        return world

    def access(self, sql, world, actor, lock=False):
        suffix = " FOR UPDATE" if self.pg and lock else ""
        row = sql("SELECT lead,guest,version FROM worlds WHERE id=?"+suffix, world).fetchone()
        if not actor or not row or actor not in row[:2]:
            raise PermissionError
        return row

    def bind_hero(self, sql, actor, world, home):
        lead, _, v = self.access(sql, home, actor)
        if lead!=actor or home==world:
            raise PermissionError
        save, _ = self.checkpoint(sql, home, v)
        _, view = simulate("step 0 0 0 -", save)
        sql("INSERT INTO visitors VALUES(?,?,?,?)",world,home,view["hero"],view["level"])

    def read(self, actor, world, since=-1):
        with self.transaction(False) as sql:
            return self.read_in(sql, actor, world, since)

    def read_in(self, sql, actor, world, since):
        row = sql("""SELECT w.lead,w.guest,w.version,s.data,v.hero,v.level,
                    (SELECT SUM(1 << (challenge-1)) FROM lessons WHERE account=?)
                    FROM worlds w LEFT JOIN settlements s ON s.world=w.id
                    LEFT JOIN visitors v ON v.world=w.id
                    WHERE w.id=? AND (w.lead=? OR w.guest=?)""",
                  actor,world,actor,actor).fetchone()
        if not row:
            raise PermissionError
        lead,guest,version,data,hero,level,marks = row
        if since==version:
            return None
        save, help_flag = self.checkpoint(sql, world, version)
        civilians = json.loads(data) if data else None
        seat = int(actor != lead)
        _, view = simulate(f"step {int(bool(guest))} {help_flag} {seat} -", save)
        story=chapter.load(sql,world,version)
        view["favors"]=story.get("favors",{})
        regions.describe(sql,world,view,civilians)
        view["request"]=regions.request_panel(story,view["nearby"][0],seat or view["phase"]!=0)
        if seat or (guest and view["phase"]==2):
            view["choices"]=[]
            view["worldActions"]=[]
        home = level if level and seat else view["level"]
        _, passport = simulate(f"passport {home} {view['level']} {marks or 0}")
        view.update(civilians=settlements.summary(civilians,view),passport=passport, visitor=hero or "Ally", home=home)
        view["chapter"]=chapter.describe(story,view,seat)
        view["wildways"]={} if seat else chapter.routes(view["chapter"],view,world)
        if view["chapter"].get("trail") or view["chapter"].get("dead") or view["chapter"].get("fighting"):
            view.update(legal="",choices=[],worldActions=[])
        return dict(view, id=world, version=version, seat=seat, paired=bool(guest))

    def change(self, actor, world, version, nonce, action):
        with self.transaction() as sql:
            lead, guest, current = self.access(sql, world, actor, True)
            old = sql("SELECT action,version FROM events WHERE world=? AND actor=? AND nonce=?",
                      world, actor, nonce).fetchone()
            if old:
                if old != (action, version+1):
                    raise Conflict
                return old[1]
            if current != version:
                raise Conflict
            seat = int(actor != lead)
            story=chapter.load(sql,world,current)
            if action.startswith("story_"):
                if seat and action not in ("story_assist","story_bracegate","story_screen","story_flank"):
                    raise PermissionError
                save,flag=self.checkpoint(sql,world,current)
                _,view=simulate(f"step {int(bool(guest))} {flag} 0 -",save)
                if view["phase"]!=0:
                    raise Conflict
                if seat and action not in chapter.describe(story,view,seat)["options"]:
                    raise PermissionError
                if action.startswith("story_pledge") or action in ("story_releasejob","story_deliverjob"):
                    local=regions.stream(sql,world,view,settlements.status(sql,world))[0]
                    regions.respond(story,local,action[6:])
                elif action.startswith("story_road"):
                    chapter.depart(story,view,world,action)
                elif action=="story_cross":
                    if "cross" not in chapter.options(story):
                        raise Conflict
                    route=story["trail"]["route"]
                    key=str(route["dest"]+1)
                    if key not in view["legal"] or story["trail"]["site"]!=view["camp"]:
                        raise Conflict
                    plan=regions.party(sql,world).get("stance","advance")
                    save,arr=simulate(f"tactics {regions.STANCES.index(plan)} {int(bool(guest))} {flag} 0 {key}",save)
                    if arr["arrived"]:
                        regions.arrive(sql,world,arr["camp"])
                    flag=arr["help"]
                    story.setdefault("crossings",[]).append(route["edge"])
                    story["crossings"]=sorted(set(story["crossings"]))
                    del story["trail"]
                    story["place"]="quay"
                elif action=="story_bracegate":
                    if not seat or action not in chapter.describe(story,view,seat)["options"]:
                        raise PermissionError
                    story["braced"]=True
                    story["log"]=(story["log"]+["Your guest wedged the ratchet in place."])[-8:]
                elif action=="story_assist":
                    if not seat or not story.get("fighting") or story.get("aid"):
                        raise PermissionError
                    story["aid"]=True
                else:
                    chapter.advance(story,action,world,view["camp"])
                chapter.save(sql,world,current+1,story)
                self.append(sql,world,current+1,actor,nonce,action,save,flag)
                return current+1
            if action=="leave" or action.startswith("restore "):
                if not guest and action=="leave":
                    raise Conflict
                if action!="leave" and seat:
                    raise PermissionError
                target = current if action=="leave" else int(action.split()[1])
                save, _ = self.checkpoint(sql, world, target)
                if action!="leave":
                    chapter.save(sql,world,current+1,chapter.load(sql,world,target))
                sql("DELETE FROM visitors WHERE world=?",world)
                sql("UPDATE worlds SET guest=NULL,invite=NULL WHERE id=?", world)
                command = "step 0 0 0 -"
            else:
                if story.get("trail") or story.get("fighting") or story.get("dead"):
                    raise Conflict
                save, flag = self.checkpoint(sql, world, current)
                if (action=="clock" or action in regions.ACTIONS) and seat:
                    raise PermissionError
                key = "-" if action=="clock" or action in regions.ACTIONS else action
                if guest and action in regions.STANCES:
                    raise PermissionError
                plan=regions.party(sql,world).get("stance","advance")
                command = f"tactics {regions.STANCES.index(plan)} {int(bool(guest))} {flag} {seat} {key}"
            save, view = simulate(command, save)
            if view["arrived"]:
                regions.arrive(sql,world,view["camp"])
            if action in regions.ACTIONS:
                view["favors"]=story.get("favors",{})
                regions.act(sql,world,view,action)
            if action=="clock":
                settlements.toggle(sql,world,view)
            if guest and view["award"]:
                sql("INSERT INTO lessons VALUES(?,?,?) ON CONFLICT(account,challenge) DO NOTHING",
                    guest,view["award"],world)
            self.append(sql, world, current+1, actor, nonce, action, save, view["help"])
            return current+1
