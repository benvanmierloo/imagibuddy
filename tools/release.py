"""The two files of a release, and the checks they must pass (docs/development-guide.md, "Releasing a version").

  python3 tools/release.py tag vX.Y.Z      is this tag the version in src/core/version.h?
  python3 tools/release.py [--since X.Y.Z] pack the gift build into .pio/release/, with a start for the notes
                                           (bun run release:files builds first)

release.yml runs both. tools/site/build.py runs check() again on the published files.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GIFT = os.path.join(ROOT, ".pio", "build", "gift")
OUT = os.path.join(ROOT, ".pio", "release")
REPO = "benvanmierloo/imagibuddy"
APP = 0x10000                       # where the firmware starts in the full image
TABLE = slice(0x8000, 0x8C00)       # the partition table inside the full image
# The website's "Update" only writes to a board with this partition table, and every device out there has it. A release
# with another table could not be installed on any of them, so it must never happen by accident.
TABLE_MD5 = "ffd44a50e998dc86a69795fc38573e04"


def fw_version():
    with open(os.path.join(ROOT, "src", "core", "version.h")) as f:
        return re.search(r'^#define FW_VERSION "(.*)"$', f.read(), re.M).group(1)


def names(version):
    return {"new": f"imagibuddy-v{version}-esp32-32e.bin", "update": f"imagibuddy-v{version}-esp32-32e-update.bin"}


def check(version, full, update):
    """Stops unless these are the full image and the update of this version, and a device can take them."""
    if len(full) % 4 or len(update) % 4:
        raise SystemExit("a file is not a multiple of 4 bytes, so the installer's check after writing would fail")
    if full[APP:] != update:
        raise SystemExit("the update is not the same firmware as the one in the full image")
    table = hashlib.md5(full[TABLE]).hexdigest()
    if table != TABLE_MD5:
        raise SystemExit(f"the partition table is another one ({table}): no existing device could be updated")
    # The version as the setup page gets it (src/setup/portal.cpp). There since 1.1.1.
    inside = sorted({v.decode() for v in re.findall(rb'"fw":"([^"\0]*)"', update)})
    if inside != [version]:
        raise SystemExit(f"the firmware says it is version {', '.join(inside) or '(none found)'}, not {version}")


def merge(path):
    """The full image: everything PlatformIO flashes on a new board, in one file."""
    # Not from `pio project metadata`: in a fresh checkout that empties the build folder.
    info = json.loads(subprocess.run(["pio", "system", "info", "--json-output"], check=True,
                                     stdout=subprocess.PIPE).stdout)
    framework = os.path.join(info["core_dir"]["value"], "packages", "framework-arduinoespressif32")
    parts = ["0x1000", os.path.join(GIFT, "bootloader.bin"), "0x8000", os.path.join(GIFT, "partitions.bin"),
             "0xe000", os.path.join(framework, "tools", "partitions", "boot_app0.bin"),
             hex(APP), os.path.join(GIFT, "firmware.bin")]
    with open(os.path.join(ROOT, "platformio.ini")) as f:
        esptool = re.search(r"platformio/tool-esptool @ \S+", f.read()).group(0).replace(" ", "")
    subprocess.run(["pio", "pkg", "exec", "-p", esptool, "--", "esptool", "--chip", "esp32", "merge-bin", "-o", path,
                    "--flash-mode", "dio", "--flash-freq", "40m", "--flash-size", "4MB", *parts], cwd=ROOT, check=True)


def pack(since):
    version = fw_version()
    file = names(version)
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    shutil.copyfile(os.path.join(GIFT, "firmware.bin"), os.path.join(OUT, file["update"]))
    merge(os.path.join(OUT, file["new"]))
    data = {}
    for kind, name in file.items():
        with open(os.path.join(OUT, name), "rb") as f:
            data[kind] = f.read()
    check(version, data["new"], data["update"])
    with open(os.path.join(ROOT, "tools", "release-notes.md"), encoding="utf-8") as f:
        text = f.read()
    for key, value in {"version": version, "since": since or "TODO", "new": file["new"], "update": file["update"],
                       "new_sha256": hashlib.sha256(data["new"]).hexdigest(),
                       "update_sha256": hashlib.sha256(data["update"]).hexdigest(), "repo": REPO}.items():
        text = text.replace("{{" + key + "}}", value)
    with open(os.path.join(OUT, "notes.md"), "w", encoding="utf-8") as f:
        f.write(text)
    print(f"ImagiBuddy {version}: {os.path.relpath(OUT, ROOT)}/")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("what", nargs="?", choices=["pack", "tag"], default="pack")
    ap.add_argument("tag", nargs="?")
    ap.add_argument("--since", help="the release before this one, for the notes")
    a = ap.parse_args()
    if a.what == "tag":
        if a.tag != f"v{fw_version()}":
            raise SystemExit(f"the tag is {a.tag}, but FW_VERSION in src/core/version.h is {fw_version()}")
    else:
        pack(a.since)
