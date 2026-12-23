"""Look at the website on this computer: bun run site. Served under /imagibuddy/, as on GitHub Pages.

The pages are the ones in site/ as they are now. What depends on the release comes from the last bun run site:build;
without one the page shows the version in src/core/version.h, and the installer has nothing to install.
"""
import http.server
import os

import build

SITE = build.SITE
BASE = "/imagibuddy/"


def version():
    try:
        with open(os.path.join(build.OUT, "version.txt")) as f:
            return f.read().strip(), "from the last bun run site:build"
    except FileNotFoundError:
        return build.release.fw_version(), "from version.h; bun run site:build adds the installer's files"


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a):
        super().__init__(*a, directory=SITE)

    def do_GET(self):
        if not self.path.startswith(BASE):
            self.send_response(302 if self.path == "/" else 404)
            self.send_header("Location", BASE)
            self.end_headers()
            return
        self.path = self.path[len(BASE) - 1:]
        name = self.path.split("?")[0].lstrip("/")
        if name in ("", "index.html"):
            self.page()
            return
        if name in ("version.txt", "firmware.json") or name.startswith("firmware/"):
            self.directory = build.OUT
        super().do_GET()

    def page(self):
        with open(os.path.join(SITE, "index.html"), encoding="utf-8") as f:
            data = build.fill(f.read(), version()[0]).encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")   # always the files as they are now
        super().end_headers()

    def log_message(self, *a):
        pass


class Server(http.server.ThreadingHTTPServer):
    request_queue_size = 128    # the default of 5 drops pictures when the browser asks for many at once


if __name__ == "__main__":
    print(f"http://127.0.0.1:8123{BASE}  (Ctrl-C stops)\nversion {' '.join(version())}", flush=True)
    try:
        Server(("127.0.0.1", 8123), Handler).serve_forever()
    except KeyboardInterrupt:
        pass
