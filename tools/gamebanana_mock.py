#!/usr/bin/env python3
"""A stand-in for GameBanana's API, for testing the app on a computer without the network: it replays answers saved
from gamebanana.com (the mod lists, a mod's page and files), the pictures, and the mods' own archives.

    python3 tools/gamebanana_mock.py <capture folder> [port]
    MM_GAMEBANANA_API=http://127.0.0.1:8766/apiv11 ./build-desktop/Compendium

The capture folder holds:
    responses.json   {"/apiv11/Mod/Index?...": "<the answer>", ...}: the request's path and query, as the app sends it
    images/<path>    pictures from images.gamebanana.com, at the same path
    files/<name>     the mods' archives, named as GameBanana names them; files.json maps a file's id to its name

Links to gamebanana.com/dl/<id> and images.gamebanana.com in the answers are pointed here. A request it has no
answer for gets a 404 and is printed, so it can be saved too. Nothing here talks to GameBanana.
"""
import json
import os
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, unquote

ROOT = sys.argv[1] if len(sys.argv) > 1 else "."
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8766
HERE = f"http://127.0.0.1:{PORT}"


def load(name, default):
    try:
        with open(os.path.join(ROOT, name), encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        return default


RESPONSES = load("responses.json", {})
FILES = load("files.json", {})


def rewrite(body):
    for a, b in (("https://images.gamebanana.com/", HERE + "/img/"),
                 ("https:\\/\\/images.gamebanana.com\\/", HERE.replace("/", "\\/") + "\\/img\\/"),
                 ("https://gamebanana.com/dl/", HERE + "/dl/"),
                 ("https:\\/\\/gamebanana.com\\/dl\\/", HERE.replace("/", "\\/") + "\\/dl\\/")):
        body = body.replace(a, b)
    return body


class Handler(BaseHTTPRequestHandler):
    def send_bytes(self, data, ctype, status=200, extra=None):
        self.send_response(status)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(data)

    def missing(self, what):
        print("MISSING", what, flush=True)
        self.send_bytes(b'{"_sErrorCode":"missing"}', "application/json", 404)

    def do_HEAD(self):
        self.do_GET()

    def do_GET(self):
        u = urlparse(self.path)
        if u.path.startswith("/apiv11/"):
            key = u.path + ("?" + u.query if u.query else "")
            body = RESPONSES.get(key)
            if body is None:
                return self.missing(key)
            return self.send_bytes(rewrite(body).encode("utf-8"), "application/json")
        if u.path.startswith("/img/"):
            p = os.path.normpath(os.path.join(ROOT, "images", unquote(u.path[5:])))
            if not p.startswith(os.path.normpath(os.path.join(ROOT, "images"))) or not os.path.isfile(p):
                return self.missing(u.path)
            ctype = "image/webp" if p.endswith(".webp") else "image/png" if p.endswith(".png") else "image/jpeg"
            with open(p, "rb") as f:
                return self.send_bytes(f.read(), ctype)
        if u.path.startswith("/dl/"):
            name = FILES.get(u.path[4:])
            p = os.path.join(ROOT, "files", name) if name else None
            if not p or not os.path.isfile(p):
                return self.missing(u.path)
            size = os.path.getsize(p)
            start, end, status = 0, size - 1, 200
            rng = self.headers.get("Range")
            if rng and rng.startswith("bytes="):
                a, _, b = rng[6:].partition("-")
                start = int(a) if a else 0
                end = int(b) if b else size - 1
                status = 206
            with open(p, "rb") as f:
                f.seek(start)
                data = f.read(end - start + 1)
            extra = {"Content-Disposition": f'attachment; filename="{name}"', "Accept-Ranges": "bytes"}
            if status == 206:
                extra["Content-Range"] = f"bytes {start}-{end}/{size}"
            return self.send_bytes(data, "application/octet-stream", status, extra)
        self.missing(u.path)

    def log_message(self, fmt, *args):
        sys.stderr.write("%s\n" % (fmt % args))


if __name__ == "__main__":
    print(f"GameBanana stand-in on {HERE}/apiv11 ({len(RESPONSES)} answers, {len(FILES)} files)", flush=True)
    ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
