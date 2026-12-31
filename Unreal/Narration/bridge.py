"""Opt-in, local Stillwater narration worker. Python 3.10+, standard library."""
import argparse
import json
import os
from pathlib import Path
import re
import time
import urllib.request
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1] / "Saved" / "Narration"


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def write(path, text):
    tmp = path.with_suffix(".pending")
    tmp.write_bytes(text.encode("utf-8"))
    tmp.replace(path)


def validate(models):
    if not isinstance(models, dict) or not 1 <= len(models) <= 24:
        raise ValueError("Configure one to 24 profiles")
    for alias, spec in models.items():
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 ._-]{0,23}", alias) or alias.lower() == "offline":
            raise ValueError("Invalid alias")
        url = urlsplit(spec["endpoint"])
        local = url.hostname in {"localhost", "127.0.0.1", "::1"}
        if not url.hostname or url.username or url.password or url.fragment or url.query:
            raise ValueError("Use an endpoint without credentials or query parameters")
        if url.scheme != "https" and not (url.scheme == "http" and local):
            raise ValueError("Plain HTTP is restricted to local models")
        if spec["format"] not in {"chat", "messages", "ollama"} or not spec["model"].strip():
            raise ValueError("Provide a wire format and model ID")
        if set(spec) - {"format", "endpoint", "model", "key_env"}:
            raise ValueError("Unknown profile field. Store keys in the environment.")
    return models


def infer(spec, prompt, tokens=8):
    mode = spec["format"]
    headers = {"Content-Type": "application/json"}
    if spec.get("key_env"):
        key = os.environ[spec["key_env"]]
        if not key:
            raise ValueError("Missing key")
        if mode == "messages":
            headers["x-api-key"] = key
        else:
            headers["Authorization"] = "Bearer " + key
    body = {"model": spec["model"], "messages": [{"role": "user", "content": prompt}]}
    if mode == "ollama":
        body.update(stream=False, options={"num_predict": tokens})
    else:
        body["max_tokens"] = tokens
    if mode == "messages":
        headers["anthropic-version"] = "2023-06-01"
    req = urllib.request.Request(spec["endpoint"], json.dumps(body).encode(), headers)
    with urllib.request.build_opener(NoRedirect()).open(req, timeout=6) as response:
        payload = json.loads(response.read(16384))
    if mode == "chat":
        return payload["choices"][0]["message"]["content"]
    if mode == "messages":
        return payload["content"][0]["text"]
    return payload["message"]["content"]


def valid_line(facts, choice):
    if not re.fullmatch(r"[S123]\|[A-Za-z ,.!?'\-]{5,58}", choice) or not re.search("[a-z]", choice):
        return False
    if facts.startswith("SPEAK "):
        return choice.startswith("S|")
    return (facts.startswith("PITCH ") and choice[0] in "123" and
            bool(re.search(r"\b" + choice[0] + r" (Scout trail|Clear a new vault|Deliver three ore)", facts.split("Day ")[0])))


class Worker:
    def __init__(self, models, limit):
        self.models = validate(models)
        self.remaining = limit
        self.cache = {}

    def select(self, text):
        alias, facts, *lines = text.splitlines()
        if not 2 <= len(lines) <= 3 or len(text) > 1536:
            return "-"
        model = self.models[alias]
        if text in self.cache:
            return self.cache[text]
        if self.remaining <= 0:
            return "-"
        self.remaining -= 1
        if facts.startswith(("SPEAK ", "PITCH ")):
            task = ("Write one first-person line in the envoy's voice, reflecting the relationship. "
                    "Prefix S|. " if facts.startswith("SPEAK ") else
                    "Choose an available job and write one in-world hook for it. Prefix the job number and |. ")
            prompt = (task + "Use only English letters, spaces and simple punctuation after the prefix, "
                      "5 to 58 characters. No new facts, outcomes, game commands or rewards. "
                      "Do not decide player feelings. Return the prefixed line alone.\n" + facts)
            choice = infer(model, prompt, 48).strip()
            if not valid_line(facts, choice):
                return "-"
        else:
            prompt = ("Choose one grounded fantasy narration line. Honor relationships and pacing. "
                      "Reply with only its single index digit.\n" + facts + "\n" +
                      "\n".join(f"{i} {line}" for i, line in enumerate(lines)))
            choice = infer(model, prompt).strip()
            if choice not in [str(i) for i in range(len(lines))]:
                return "-"
        self.cache[text] = choice
        return choice

    def poll(self, root):
        for task in root.glob("*.ask"):
            if not re.fullmatch("[0-9a-fA-F]{32}", task.stem) or task.is_symlink():
                continue
            try:
                if time.time() - task.stat().st_mtime > 9 or task.stat().st_size > 2048:
                    task.unlink(missing_ok=True)
                    continue
                text = task.read_text(encoding="utf-8")
                try:
                    result = self.select(text)
                except Exception as exc:
                    print("Offline fallback", type(exc).__name__, flush=True)
                    result = "-"
                if task.exists():
                    write(task.with_suffix(".reply"), result)
                    task.unlink(missing_ok=True)
            except OSError:
                continue


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("config", type=Path)
    parser.add_argument("--max-calls", type=int, default=20)
    args = parser.parse_args()
    if not 0 <= args.max_calls <= 10000:
        parser.error("Choose a request limit from 0 to 10000")
    worker = Worker(json.loads(args.config.read_text(encoding="utf-8-sig")), args.max_calls)
    ROOT.mkdir(parents=True, exist_ok=True)
    registry = ROOT / "aliases.txt"
    write(registry, "\n".join(worker.models))
    print("Profiles available", list(worker.models), flush=True)
    try:
        while True:
            worker.poll(ROOT)
            time.sleep(.15)
    except KeyboardInterrupt:
        pass
    finally:
        registry.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
