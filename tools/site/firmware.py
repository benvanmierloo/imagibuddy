"""The firmware files the website installs (site/firmware/), from the GitHub release named in site/firmware.json.

  bun run site:firmware          download them and check them against site/firmware.json (pages.yml does this too)
  bun run site:firmware 1.2.0    point site/firmware.json at that published release, then the same

A browser can't download from a GitHub release for another site's page, so the page needs its own copy. The files are
not committed. The full image and the update are the release's two files (docs/development-guide.md, "Releasing").
"""
import hashlib
import json
import os
import subprocess
import sys

SITE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "site")
LIST = os.path.join(SITE, "firmware.json")
RELEASES = "https://github.com/benvanmierloo/imagibuddy/releases/download"
TABLE = slice(0x8000, 0x8C00)       # the partition table inside the full image


def fetch(version, name):
    path = os.path.join(SITE, "firmware", name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    subprocess.run(["curl", "-fsSL", "--retry", "3", "-o", path, f"{RELEASES}/v{version}/{name}"], check=True)
    with open(path, "rb") as f:
        return f.read()


def describe(version):
    names = {"new": f"imagibuddy-v{version}-esp32-32e.bin", "update": f"imagibuddy-v{version}-esp32-32e-update.bin"}
    out = {"version": version}
    for kind, name in names.items():
        data = fetch(version, name)
        if len(data) % 4:
            raise SystemExit(f"{name}: not a multiple of 4 bytes, so the check after writing would fail")
        out[kind] = {"file": name, "sha256": hashlib.sha256(data).hexdigest(), "md5": hashlib.md5(data).hexdigest()}
        if kind == "new":
            out["table_md5"] = hashlib.md5(data[TABLE]).hexdigest()
            full = data
    if full[0x10000:] != data:
        raise SystemExit("the update is not the same firmware as the one in the full image")
    return out


if __name__ == "__main__":
    with open(LIST) as f:
        want = json.load(f)
    got = describe(sys.argv[1] if len(sys.argv) > 1 else want["version"])
    if len(sys.argv) > 1:
        with open(LIST, "w") as f:
            f.write(json.dumps(got, indent=2) + "\n")
    elif got != want:
        raise SystemExit("the release's files are not the ones in site/firmware.json. If the release was replaced on "
                         f"purpose: bun run site:firmware {want['version']}, then commit site/firmware.json")
    print(f"site/firmware/: ImagiBuddy {got['version']}")
