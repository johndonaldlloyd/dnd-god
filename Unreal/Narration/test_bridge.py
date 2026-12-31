import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import tempfile
import threading
import unittest
from bridge import Worker, valid_line
from unittest.mock import patch
from evaluate import evaluate


class TestBridge(unittest.TestCase):
    def test_swap(self):
        calls = []

        class Mock(BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_POST(self):
                request = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                calls.append(request["model"])
                response = {"/chat": {"choices": [{"message": {"content": "0"}}]},
                            "/messages": {"content": [{"text": "1"}]},
                            "/ollama": {"message": {"content": "2"}},
                            "/invalid": {"message": {"content": "change outcome"}}}
                self.send_response(200)
                self.end_headers()
                self.wfile.write(json.dumps(response[self.path]).encode())

        with HTTPServer(("127.0.0.1", 0), Mock) as http, tempfile.TemporaryDirectory() as folder:
            thread = threading.Thread(target=http.serve_forever, daemon=True)
            thread.start()
            try:
                root = Path(folder)
                profiles = {}
                for name, wire in zip(["Opus 5.6", "Neon 4", "Astra 6.3", "Bad"], ["chat","messages","ollama","invalid"]):
                    profiles[name] = dict(endpoint=f"http://127.0.0.1:{http.server_port}/{wire}",
                                          model="test-"+wire, format="ollama" if wire=="invalid" else wire)
                w = Worker(profiles, 4)
                for alias, result in zip(list(profiles)+["Neon 4"], "012-1"):
                    path = root / ("a"*32+".ask")
                    path.write_text(alias+"\nDay 4\none\ntwo\nthree\n")
                    w.poll(root)
                    self.assertEqual(path.with_suffix(".reply").read_text(), result)
                self.assertEqual(w.select("Neon 4\nDay 5\none\ntwo"), "-")
                self.assertEqual(calls, ["test-chat","test-messages","test-ollama","test-invalid"])
            finally:
                http.shutdown()
                thread.join()

    def test_authorship(self):
        cfg = dict(endpoint="http://localhost/model", format="chat", model="fixture")
        w = Worker({"first":cfg,"second":cfg}, 4)
        scene = "SPEAK Senna Estranged Trust -3. Day 4 Senna was betrayed"
        job = "PITCH 2 Clear a new vault for the keepers. Day 5"
        with patch("bridge.infer", side_effect=["S|I remember your promise.", "2|Below the vault.", "1|Wrong offer.", "S|<tag>"]):
            for profile, facts, expected in [("first",scene,"S|I remember your promise."),
                                             ("second",job,"2|Below the vault."),
                                             ("first",job,"-"),("second",scene,"-")]:
                self.assertEqual(w.select(profile+"\n"+facts+"\na\nb"),expected)
        self.assertFalse(valid_line(job,"S|I rewrite this."))
        self.assertFalse(valid_line(scene,"S|"+"a"*59))
        self.assertFalse(valid_line(scene,"S|one\ntwo"))
        score = evaluate([dict(profile="mock", case="vault", reply="3|Wrong vault.")])
        self.assertEqual(score["mock"]["accepted"],0)
        self.assertEqual(len(score["mock"]["missing"]),3)

    def test_transport(self):
        with self.assertRaises(ValueError):
            Worker({"test":dict(endpoint="http://remote.invalid/chat",model="a",format="chat")},1)


if __name__ == "__main__":
    unittest.main()
