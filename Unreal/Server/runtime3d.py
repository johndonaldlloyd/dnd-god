"""Cache the pinned Babylon.js browser distribution locally for the phone launcher."""
import hashlib
import io
from pathlib import Path
import tarfile
import tempfile
import urllib.request

VERSION = "7.54.3"
ASSET = Path(__file__).parent / ".venv" / ("babylon-" + VERSION + ".js")
ARCHIVE = "0e96371df3b504569321a81665def545134c9a65a1118366f6269b80ef0312d4"
SCRIPT = "420088fc4c31c22591703ce207c7736f15419faa556b0678d28f71dbf7ea523a"


def ready():
    return ASSET.is_file() and hashlib.sha256(ASSET.read_bytes()).hexdigest() == SCRIPT


def install():
    if ready():
        return
    print("Downloading Babylon.js", VERSION, "for local 3D play")
    url = f"https://registry.npmjs.org/babylonjs/-/babylonjs-{VERSION}.tgz"
    with urllib.request.urlopen(url, timeout=30) as response:
        archive = response.read(20_000_000)
    if hashlib.sha256(archive).hexdigest() != ARCHIVE:
        raise ValueError("Unexpected Babylon archive")
    with tarfile.open(fileobj=io.BytesIO(archive), mode="r:gz") as pack:
        script = pack.extractfile("package/babylon.js").read()
    if hashlib.sha256(script).hexdigest() != SCRIPT:
        raise ValueError("Unexpected Babylon script")
    ASSET.parent.mkdir(exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=ASSET.parent, delete=False) as f:
        f.write(script)
    Path(f.name).replace(ASSET)


if __name__ == "__main__":
    install()
