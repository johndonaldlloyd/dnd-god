"""Local authoritative simulation. One isolated native process per transition."""
import json
import subprocess
from pathlib import Path

BINARY = Path(__file__).with_name("engine")


def simulate(command, save=""):
    process = subprocess.run([BINARY], input=(command+"\n"+save).encode(),
                             stdout=subprocess.PIPE, timeout=10)
    if process.returncode == 2:
        raise ValueError("Unavailable action or invalid hero")
    process.check_returncode()
    size, data = process.stdout.split(b"\n", 1)
    n = int(size)
    return data[:n].decode(), json.loads(data[n:])
