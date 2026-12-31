"""Offline tests. No credentials or external endpoints required."""
import tempfile
import time
import unittest
from unittest.mock import patch
from urllib.parse import parse_qs, urlsplit

import jwt
from cryptography.hazmat.primitives.asymmetric import rsa

import chatgpt_link as link


class PlanTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.store = link.Accounts(folder.name)
        self.http = self.enterContext(patch.object(link, "request"))
        self.identity = self.enterContext(patch.object(link, "verify", return_value={"sub":"fixture"}))
        self.tokens = dict(access_token="first", refresh_token="rotate", token_type="Bearer",
                           expires_in=3600, scope=link.SCOPES, id_token="fake")
        self.http.return_value = self.tokens
        self.query = parse_qs(urlsplit(self.call("link")["url"]).query)
        self.reply = dict(state=self.query["state"][0], client_id="oaiapp_fixture", code="code")

    def call(self, op, **data):
        return self.store.run("alice", "session", dict(op=op, **data))

    def test_binding_and_restart(self):
        for who, session in [("bob","session"),("alice","other")]:
            with self.assertRaises(link.LinkError):
                self.store.run(who, session, dict(op="finish", **self.reply))
        self.http.assert_not_called()
        self.call("finish", **self.reply)
        verifier = self.http.call_args.kwargs["form"]["code_verifier"]
        challenge = link.base64.urlsafe_b64encode(link.hashlib.sha256(verifier.encode()).digest())
        self.assertEqual(challenge.rstrip(b"=").decode(), self.query["code_challenge"][0])
        self.identity.assert_called_with("fake","oaiapp_fixture",self.query["nonce"][0])
        with self.assertRaises(link.LinkError):
            self.call("finish", **self.reply)
        self.store = link.Accounts(self.store.root)
        self.assertTrue(self.call("account")["linked"])
        self.assertFalse(self.store.run("bob","other",{"op":"account"})["linked"])
        for path in self.store.root.iterdir():
            self.assertEqual(path.stat().st_mode & 0o777, 0o600)

    def test_expired(self):
        with patch.object(link.time,"monotonic",return_value=time.monotonic()+610):
            with self.assertRaises(link.LinkError):
                self.call("finish", **self.reply)
        self.http.assert_not_called()

    def test_missing_permission(self):
        self.tokens["scope"]="openid"
        with self.assertRaises(link.LinkError):
            self.call("finish", **self.reply)
        self.assertFalse(self.call("account")["linked"])

    def test_rotation_and_models(self):
        self.tokens["expires_in"]=1
        self.call("finish", **self.reply)
        models = dict(models=[dict(visibility="hidden",slug="hidden"),
                              dict(visibility="list",slug="test",display_name="Example")])
        self.http.side_effect=[dict(self.tokens,expires_in=3600,access_token="next",refresh_token="new"),
                               models,models,models,("Ready","actual")]
        self.assertEqual(self.call("models")["models"],[dict(slug="test",name="Example")])
        self.assertEqual(self.http.call_args.kwargs["bearer"],"next")
        with self.assertRaises(link.LinkError):
            self.call("probe",slug="hidden")
        self.assertEqual(self.call("probe",slug="test"),dict(line="Ready",model="actual"))
        payload=self.http.call_args.kwargs["payload"]
        self.assertTrue(payload["stream"])
        self.assertFalse(payload["store"])
        self.http.side_effect=[dict(revocation_endpoint=link.ISSUER+"/revoke"),True]
        self.assertTrue(self.call("unlink")["revoked"])
        self.assertEqual(self.http.call_args.kwargs["form"]["token"],"new")
        self.assertFalse(self.call("account")["linked"])

    def test_disconnect_offline(self):
        self.call("finish", **self.reply)
        self.http.side_effect=TimeoutError()
        self.assertFalse(self.call("unlink")["revoked"])
        self.assertFalse(self.call("account")["linked"])

    def test_stream(self):
        delta=b'data: {"type":"response.output_text.delta","delta":"Ready"}'
        for end in [b'data: [DONE]',b'data: {"type":"response.failed"}']:
            with self.assertRaises(link.LinkError):
                link.completed([delta,end])
        end=b'data: {"type":"response.completed","response":{"model":"actual","status":"completed"}}'
        self.assertEqual(link.completed([delta,end]),("Ready","actual"))


class IdentityTests(unittest.TestCase):
    @patch.object(jwt,"PyJWKClient")
    def test_identity(self, jwks):
        key=rsa.generate_private_key(public_exponent=65537,key_size=2048)
        jwks.return_value.get_signing_key_from_jwt.return_value.key=key.public_key()
        claims=dict(exp=time.time()+120,iat=time.time(),nonce="nonce",iss=link.ISSUER,sub="u",aud="a")
        token=jwt.encode(claims,key,algorithm="RS256")
        self.assertEqual(link.verify(token,"a","nonce")["sub"],"u")
        with self.assertRaises(link.LinkError):
            link.verify(token,"a","wrong")
        with self.assertRaises(jwt.InvalidAudienceError):
            link.verify(token,"b","nonce")
