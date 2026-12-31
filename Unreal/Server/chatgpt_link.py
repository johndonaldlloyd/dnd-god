"""Direct ChatGPT plan access for an individual loopback installation."""
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid

import jwt
class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


ISSUER = "https://auth.openai.com"
RESOURCE = "https://api.openai.com/v1"
TOKEN = ISSUER + "/api/accounts/oauth/token"
CALLBACK = "http://127.0.0.1:8787/auth/callback"
DYNAMIC = "dynamic_agent_client"
SCOPES = "openid profile email offline_access resource.invoke chatgpt.tokens.use.direct"
APP_NAME = os.getenv("STILLWATER_APP_NAME","Stillwater")


class LinkError(Exception):
    """Only fixed, public messages cross the API."""


def completed(stream):
    chunks = []
    for line in stream:
        if not line.startswith(b"data:"):
            continue
        data = line[5:].strip()
        if data==b"[DONE]":
            break
        event = json.loads(data)
        kind = event.get("type")
        if kind=="response.output_text.delta":
            chunks.append(event["delta"])
        elif kind in ("error","response.failed","response.incomplete"):
            code=((event.get("response") or {}).get("error") or event.get("error") or event).get("code","")
            if code in ("subscription_sharing_usage_limit_exceeded","subscription_sharing_usage_unavailable"):
                raise LinkError("ChatGPT usage unavailable. Check Manage usage.")
            break
        elif kind=="response.completed":
            result = event["response"]
            if result.get("status")!="completed":
                break
            text = "".join(chunks).strip()
            if not text:
                text = "".join(part["text"] for item in result.get("output",[])
                               for part in item.get("content",[]) if part["type"]=="output_text").strip()
            return text,result.get("model")
    raise LinkError("ChatGPT did not complete the request. No result applied.")


def request(url, *, form=None, bearer=None, payload=None, revoke=False):
    data = None
    headers = {}
    if form is not None:
        data = urllib.parse.urlencode(form).encode()
    if bearer:
        headers["Authorization"]="Bearer "+bearer
    if payload is not None:
        data=json.dumps(payload).encode()
        headers["Content-Type"]="application/json"
        headers["Accept"]="text/event-stream"
    req = urllib.request.Request(url,data,headers)
    try:
        with urllib.request.build_opener(NoRedirect()).open(req,timeout=45 if payload else 12) as r:
            if revoke:
                return r.status==200
            if payload:
                return completed(r)
            return json.loads(r.read(2097152))
    except urllib.error.HTTPError as e:
        if e.code==429:
            raise LinkError("Usage limit reached. Check Manage usage.") from None
        if e.code in (400,401,403):
            raise LinkError("OpenAI declined this request. Check eligibility or reconnect.") from None
        raise LinkError("OpenAI is unavailable. Try again later.") from None


def verify(encoded,client,nonce):
    keys=jwt.PyJWKClient(ISSUER+"/.well-known/jwks.json",timeout=8)
    key=keys.get_signing_key_from_jwt(encoded)
    claims=jwt.decode(encoded,key.key,algorithms=["RS256"],audience=client,issuer=ISSUER,
                      options={"require":["exp","iat","sub","nonce","iss","aud"]})
    if claims["nonce"]!=nonce or not claims["sub"] or claims.get("azp",client)!=client:
        raise LinkError("Account verification failed.")
    return claims


class Accounts:
    def __init__(self,root=None):
        self.root=Path(root or Path.home()/".config"/"stillwater"/"chatgpt")
        self.root.mkdir(parents=True,exist_ok=True,mode=0o700)
        self.root.chmod(0o700)
        self.guard=threading.RLock()
        self.pending={}
        self.locks={}
        self.host=self.load("host").get("id") or uuid.uuid4().urn
        self.save("host",{"id":self.host})

    def load(self,key):
        path=self.root/(key+".json")
        return json.loads(path.read_text()) if path.exists() else {}

    def save(self,key,record):
        with tempfile.NamedTemporaryFile(dir=self.root,mode="w",delete=False) as f:
            json.dump(record,f)
            f.flush()
            os.fsync(f.fileno())
        os.replace(f.name,self.root/(key+".json"))

    def begin(self,key,session,record):
        verifier=secrets.token_urlsafe(64)
        nonce=secrets.token_urlsafe(32)
        state=secrets.token_urlsafe(32)
        client=record.get("client_id",DYNAMIC)
        params=dict(response_type="code",client_id=client,redirect_uri=CALLBACK,
                    resource=RESOURCE,ext_agent_host_id=self.host,scope=SCOPES,
                    nonce=nonce,state=state,code_challenge_method="S256",
                    code_challenge=base64.urlsafe_b64encode(
                        hashlib.sha256(verifier.encode()).digest()).rstrip(b"=").decode())
        if client==DYNAMIC:
            params["agent_name_hint"]=APP_NAME
        self.pending[key]=(session,time.monotonic()+600,state,nonce,verifier,client)
        return {"url":ISSUER+"/api/accounts/authorize?"+urllib.parse.urlencode(params)}

    def update(self,key,record,tokens):
        scopes=tokens.get("scope",record.get("scope",""))
        if "chatgpt.tokens.use.direct" not in scopes.split():
            raise LinkError("ChatGPT plan permission was not granted.")
        if tokens.get("token_type","").lower()!="bearer" or not tokens.get("access_token"):
            raise LinkError("OpenAI did not return a usable session.")
        fresh=dict(record,access=tokens["access_token"],expires=time.time()+int(tokens["expires_in"]),
                   refresh=tokens.get("refresh_token") or record.get("refresh"),scope=scopes)
        if not fresh["refresh"]:
            raise LinkError("Reauthorization required.")
        self.save(key,fresh)
        return fresh

    def finish(self,key,session,record,body):
        pending=self.pending.get(key)
        if not pending or pending[0]!=session or pending[1]<time.monotonic() or pending[2]!=body.get("state"):
            raise LinkError("Sign-in expired or belongs to another session. Start again.")
        _,_,_,nonce,verifier,client=self.pending.pop(key)
        if body.get("error") or not body.get("code"):
            raise LinkError("Sign-in cancelled or declined.")
        issued=body.get("client_id") or client
        if issued==DYNAMIC or not re.fullmatch(r"[A-Za-z0-9_-]{1,256}",issued) or client not in (DYNAMIC,issued):
            raise LinkError("Invalid client registration.")
        tokens=request(TOKEN,form=dict(grant_type="authorization_code",client_id=issued,
            code=body["code"],code_verifier=verifier,redirect_uri=CALLBACK,resource=RESOURCE))
        claims=verify(tokens["id_token"],issued,nonce)
        if record.get("sub",claims["sub"])!=claims["sub"]:
            raise LinkError("The selected ChatGPT account changed. Disconnect first.")
        self.update(key,dict(client_id=issued,sub=claims["sub"],label=claims.get("email") or
                    "Account …"+claims["sub"][-6:],id_token=tokens["id_token"]),tokens)
        return {"linked":True,"first":not record}

    def disconnect(self,key,record):
        self.pending.pop(key,None)
        confirmed=False
        try:
            if not record.get("refresh"):
                return {"revoked":True}
            url=request(ISSUER+"/.well-known/openid-configuration")["revocation_endpoint"]
            if not url.startswith(ISSUER+"/"):
                raise LinkError("Invalid revocation service")
            for delay in (0,1):
                time.sleep(delay)
                try:
                    confirmed=request(url,form=dict(client_id=record["client_id"],
                        token=record["refresh"],token_type_hint="refresh_token"),revoke=True)
                    if confirmed:
                        break
                except Exception:
                    continue
        except Exception:
            confirmed=False
        finally:
            (self.root/(key+".json")).unlink(missing_ok=True)
        return {"revoked":confirmed}

    def run(self,actor,session,body,scene=None):
        key=hashlib.sha256(actor.encode()).hexdigest()
        with self.guard:
            lock=self.locks.setdefault(key,threading.Lock())
        with lock:
            record=self.load(key)
            op=body["op"]
            if op=="link":
                return self.begin(key,session,record)
            if op=="finish":
                return self.finish(key,session,record,body)
            if op=="unlink":
                return self.disconnect(key,record)
            if op=="account":
                return {"linked":bool(record),"label":record.get("label")}
            if not record:
                raise LinkError("Connect ChatGPT first.")
            if record["expires"]<time.time()+90:
                record=self.update(key,record,request(TOKEN,form=dict(grant_type="refresh_token",
                    client_id=record["client_id"],refresh_token=record["refresh"],resource=RESOURCE)))
            bearer=record["access"]
            models=[dict(slug=m["slug"],name=m["display_name"]) for m in
                    request(RESOURCE+"/models",bearer=bearer)["models"] if m.get("visibility")=="list"]
            if op=="models":
                return {"models":models}
            slug=body.get("slug")
            if not slug or slug not in [m["slug"] for m in models]:
                raise LinkError("Model unavailable for this account. Refresh models.")
            if op=="probe":
                prompt="Reply with the single word Ready."
            elif op=="ask" and scene:
                import dm
                prompt=dm.prompt(scene)
            elif op=="plan_scene" and scene:
                facts,lines=scene
                prompt="Select the best narration for the supplied facts. Reply with only 0, 1, or 2.\n"+facts+"\n"+json.dumps(lines)
            else:
                raise LinkError("Unknown request.")
            answer,used=request(RESOURCE+"/responses",bearer=bearer,payload=dict(
                model=slug,input=[dict(role="user",content=prompt)],stream=True,store=False))
            if not used or not answer:
                raise LinkError("No completed model output.")
            if op=="probe":
                if answer.strip(".! ").lower()!="ready":
                    raise LinkError("Unexpected test response. Check usage before retrying.")
                return dict(model=used,line="Ready")
            if op=="ask":
                try:
                    return dict(dm.parse(scene,answer),model=used)
                except ValueError:
                    raise LinkError("Unusable DM response. No action taken.") from None
            if answer not in ("0","1","2"):
                raise LinkError("Invalid scene selection. No action taken.")
            return dict(model=used,line=lines[int(answer)])
