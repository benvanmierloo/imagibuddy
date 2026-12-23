"""The website as it is published (tools/site/build/): site/, plus everything that depends on the latest release.

  bun run site:build      (pages.yml runs the same)

The latest published GitHub release is the only source: its number goes into the line at the top of the page and into
version.txt (which every device reads at night), its two files into firmware/ and their checksums into firmware.json
(for site/install.js; a browser can't download from a GitHub release for another site's page). Any doubt about the
release stops the build, and then the site that is online stays as it is.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
import release  # noqa: E402  (tools/release.py)

SITE = os.path.join(HERE, "..", "..", "site")
OUT = os.path.join(HERE, "build")
LATEST = f"https://api.github.com/repos/{release.REPO}/releases/latest"     # never a draft or a pre-release
MARK = "{{version}}"


def curl(url, token=None):
    # The token goes over stdin, so it is not in the process list. Without one GitHub answers too, only less often.
    config = f'header = "Authorization: Bearer {token}"\n' if token else ""
    return subprocess.run(["curl", "-fsSL", "--retry", "3", "--config", "-", url], input=config.encode(), check=True,
                          stdout=subprocess.PIPE).stdout


def version_of(info):
    tag = re.fullmatch(r"v(\d{1,3}\.\d{1,3}\.\d{1,3})", info["tag_name"])
    if info["draft"] or info["prerelease"] or not tag:
        raise SystemExit(f"the latest release ({info['tag_name']}) is not a published version vX.Y.Z")
    return tag.group(1)


def download(info, name):
    asset = next((a for a in info["assets"] if a["name"] == name), None)
    if not asset:
        raise SystemExit(f"release {info['tag_name']} has no file {name}")
    try:                        # the copy from the last build, if it is still the same file
        with open(os.path.join(OUT, "firmware", name), "rb") as f:
            data = f.read()
    except FileNotFoundError:
        data = b""
    for fetch in (False, True):
        if fetch:
            data = curl(asset["browser_download_url"])
        if f"sha256:{hashlib.sha256(data).hexdigest()}" == asset["digest"]:
            return data
    raise SystemExit(f"{name}: the download is not the file GitHub has ({asset['digest']})")


def fill(html, version):
    """The version in the line at the top of the page, once per language."""
    note = html[html.index("<!-- UPDATE NOTE"):html.index("<!-- END UPDATE NOTE")]
    lines = [re.search(rf'<p lang="{lang}">.*{re.escape(MARK)}.*</p>', note) for lang in ("en", "nl")]
    if not all(lines) or html.count(MARK) != 2:
        raise SystemExit(f"site/index.html: {MARK} must be in the UPDATE NOTE once in English and once in Dutch")
    return html.replace(MARK, version)


def build(info):
    version = version_of(info)
    file = release.names(version)
    data = {kind: download(info, name) for kind, name in file.items()}
    release.check(version, data["new"], data["update"])
    with open(os.path.join(SITE, "index.html"), encoding="utf-8") as f:
        html = fill(f.read(), version)

    shutil.rmtree(OUT, ignore_errors=True)
    shutil.copytree(SITE, OUT, ignore=shutil.ignore_patterns(".*"))
    os.makedirs(os.path.join(OUT, "firmware"))
    for kind, name in file.items():
        with open(os.path.join(OUT, "firmware", name), "wb") as f:
            f.write(data[kind])
    listing = {"version": version, "table_md5": release.TABLE_MD5}
    for kind, name in file.items():
        listing[kind] = {"file": name, "sha256": hashlib.sha256(data[kind]).hexdigest(),
                         "md5": hashlib.md5(data[kind]).hexdigest()}
    for name, text in {"index.html": html, "version.txt": version + "\n",
                       "firmware.json": json.dumps(listing, indent=2) + "\n"}.items():
        with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
            f.write(text)
    print(f"{os.path.relpath(OUT)}: the website with ImagiBuddy {version}")


if __name__ == "__main__":
    build(json.loads(curl(LATEST, os.environ.get("GH_TOKEN"))))
