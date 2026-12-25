#!/usr/bin/env python3
"""A stand-in for MEGA's folder-link API, for testing the app on a computer: it shares a folder of yours as a MEGA
folder link would, encrypted the way MEGA's clients upload files (mega.py's encryption, see
tests/fixtures/mega/make_fixture.py), and answers the two requests the app makes (list the folder, download a file).

    pip install pycryptodome mega.py
    python3 tools/mega_mock.py <folder to share> [port]
    MM_MEGA_API=http://127.0.0.1:8765/cs ./build-desktop/Compendium

It prints the folder link to paste in the app. Nothing here talks to MEGA.
"""
import base64
import importlib.util
import json
import os
import sys
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import parse_qs, urlparse

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location(
    "make_fixture", os.path.join(HERE, "..", "tests", "fixtures", "mega", "make_fixture.py"))
fx = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(fx)
mc = fx.mc

FOLDER_ID = "MoCkFoLd"


def share(root):
    folder_key = [fx.rand32() for _ in range(4)]
    nodes, blobs = [], {}
    counter = [0]

    def handle():
        counter[0] += 1
        return "H%07d" % counter[0]

    def add_folder(path, parent):
        h = handle()
        k = [fx.rand32() for _ in range(4)]
        nodes.append({"h": h, "p": parent, "u": "MockOwner00", "t": 1, "a": fx.attrs(os.path.basename(path) or "Shared", k),
                      "k": "MockOwner00:" + mc.a32_to_base64(mc.encrypt_key(k, folder_key)), "ts": 0})
        for name in sorted(os.listdir(path)):
            full = os.path.join(path, name)
            if os.path.isdir(full):
                add_folder(full, h)
            elif os.path.isfile(full):
                with open(full, "rb") as f:
                    data = f.read()
                enc, key, key4 = fx.encrypt_file(data)
                fh = handle()
                nodes.append({"h": fh, "p": h, "u": "MockOwner00", "t": 0, "a": fx.attrs(name, key4),
                              "k": "MockOwner00:" + mc.a32_to_base64(mc.encrypt_key(key, folder_key)), "s": len(data), "ts": 0})
                blobs[fh] = enc
        return h

    add_folder(os.path.abspath(root), "NoParent")
    return folder_key, nodes, blobs


def main():
    root = sys.argv[1]
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8765
    folder_key, nodes, blobs = share(root)
    link = "https://mega.nz/folder/%s#%s" % (FOLDER_ID, mc.a32_to_base64(folder_key))

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def send(self, code, body, kind="application/json"):
            self.send_response(code)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_POST(self):
            url = urlparse(self.path)
            q = parse_qs(url.query)
            body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
            if url.path != "/cs" or q.get("n", [""])[0] != FOLDER_ID:
                return self.send(200, b"[-9]")
            req = json.loads(body)[0]
            if req.get("a") == "f":
                return self.send(200, json.dumps([{"f": nodes, "ok": [], "s": [], "noc": 1}]).encode())
            if req.get("a") == "g" and req.get("n") in blobs:
                h = req["n"]
                answer = [{"s": len(blobs[h]), "g": "http://127.0.0.1:%d/dl/%s" % (port, h)}]
                return self.send(200, json.dumps(answer).encode())
            return self.send(200, b"[-2]")

        def do_GET(self):
            h = self.path.rsplit("/", 1)[-1]
            if self.path.startswith("/dl/") and h in blobs:
                return self.send(200, blobs[h], "application/octet-stream")
            return self.send(404, b"")

    print("Folder link:", link, flush=True)
    print("Serving %d items on http://127.0.0.1:%d/cs" % (len(nodes), port), flush=True)
    HTTPServer(("127.0.0.1", port), Handler).serve_forever()


if __name__ == "__main__":
    main()
