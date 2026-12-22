"""Look at the website on this computer: bun run site. Served under /imagibuddy/, as on GitHub Pages."""
import http.server
import os

SITE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "site")
BASE = "/imagibuddy/"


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
        super().do_GET()

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")   # always the files as they are now
        super().end_headers()

    def log_message(self, *a):
        pass


class Server(http.server.ThreadingHTTPServer):
    request_queue_size = 128    # the default of 5 drops pictures when the browser asks for many at once


if __name__ == "__main__":
    print(f"http://127.0.0.1:8123{BASE}  (Ctrl-C stops)", flush=True)
    try:
        Server(("127.0.0.1", 8123), Handler).serve_forever()
    except KeyboardInterrupt:
        pass
