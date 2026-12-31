"""Exercise the compiled game through three local narrator profiles."""
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
from bridge import Worker, write

calls = []


class Mock(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        calls.append(data["model"])
        prompt = data["messages"][0]["content"]
        reply = "0"
        if "SPEAK " in prompt:
            reply = "S|The ink is still wet on our vows."
        if "PITCH " in prompt:
            reply = "3|We need iron for the road."
        self.send_response(200)
        self.end_headers()
        self.wfile.write(json.dumps({"choices": [{"message": {"content": reply}}]}).encode())


def main(binary):
    with HTTPServer(("127.0.0.1", 0), Mock) as server, tempfile.TemporaryDirectory() as folder:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        root = Path(folder) / "Saved" / "Narration"
        root.mkdir(parents=True)
        profiles = {alias: dict(endpoint=f"http://127.0.0.1:{server.server_port}/chat", format="chat", model=f"test-{i}")
                    for i, alias in enumerate(["Opus 5.6", "Neon 4", "Astra 6.3"])}
        worker = Worker(profiles, 30)
        write(root / "aliases.txt", "\n".join(profiles))
        game = subprocess.Popen([str(Path(binary).resolve()), "--bridge"], cwd=folder, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, text=True)

        def poll():
            while game.poll() is None:
                worker.poll(root)
                time.sleep(.02)

        thread = threading.Thread(target=poll, daemon=True)
        thread.start()
        try:
            keys = ("2 5 6 9 Q G R H N X V V V P M A Y E U T 1 3 3 3 7 F G 2 3 G "
                    "3 2 T 1 G 4 2 3 2 4 O O G 5 O 3 O G G Q T 5 4")
            out, _ = game.communicate(keys, timeout=25)
            assert game.returncode == 0 and len(set(calls)) == 3
            assert "Offer 3 | We need iron" in out and "Senna | The ink" in out
            assert "completed Deliver" in out and "Unavailable." not in out
        finally:
            if game.poll() is None:
                game.kill()
                game.wait()
            thread.join()
            server.shutdown()


if __name__ == "__main__":
    main(sys.argv[1])
