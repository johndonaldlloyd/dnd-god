"""Bounded native worker pool. Only the transaction store retains world state."""
import atexit
from functools import lru_cache
import json
import subprocess
from pathlib import Path
from queue import LifoQueue
from threading import Timer

BINARY = Path(__file__).with_name("engine")
workers = LifoQueue(6)
for _ in range(workers.maxsize):
    workers.put(None)


def stop(proc):
    if proc:
        proc.kill()
        proc.wait()
        proc.stdin.close()
        proc.stdout.close()


@atexit.register
def shutdown():
    while not workers.empty():
        stop(workers.get_nowait())


def exchange(frame):
    if len(frame)>4194304:
        raise ValueError("Save too large")
    proc = workers.get(timeout=12)
    try:
        if proc is None or proc.poll() is not None:
            stop(proc)
            proc = subprocess.Popen([BINARY], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        timer = Timer(10, proc.kill)
        timer.start()
        try:
            proc.stdin.write(str(len(frame)).encode()+b"\n"+frame)
            proc.stdin.flush()
            status, size = map(int, proc.stdout.readline(64).split())
            if not 0<=size<=8388608:
                raise RuntimeError("Invalid native response")
            body = proc.stdout.read(size)
            if len(body)!=size:
                raise RuntimeError("Truncated response")
        finally:
            timer.cancel()
            timer.join()
    except Exception as error:
        stop(proc)
        proc = None
        raise RuntimeError("Native worker unavailable") from error
    finally:
        workers.put(proc)
    if status==2:
        raise ValueError("Unavailable action or invalid hero")
    if status:
        raise RuntimeError("Invalid native state")
    return body


# Cache immutable responses only. Decode a fresh view per caller before enrichment.
projection = lru_cache(maxsize=512)(exchange)


def simulate(command, save=""):
    readonly = command.startswith("passport ") or (command.startswith("step ") and command.endswith(" -"))
    worker = projection if readonly else exchange
    size, data = worker((command+"\n"+save).encode()).split(b"\n", 1)
    n = int(size)
    return data[:n].decode(), json.loads(data[n:])
