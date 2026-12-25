#!/usr/bin/env python3
"""Makes tests/fixtures/mega/folder.json: a MEGA folder link's listing and its files, encrypted the way MEGA's
clients upload them. The encryption is mega.py's (https://github.com/odwyersoftware/mega.py, Apache-2.0): its
crypto helpers, and the steps of its Mega.upload(). That's an implementation independent of the app's, so the
app's decryption and integrity check are tested against it.

    pip install pycryptodome mega.py
    python3 tests/fixtures/mega/make_fixture.py
"""
import base64
import hashlib
import importlib.util
import json
import os
import random

from Crypto.Cipher import AES
from Crypto.Util import Counter

# mega/crypto.py on its own (mega/__init__ imports a library that breaks on recent Pythons).
_spec = importlib.util.find_spec("mega")
_path = os.path.join(_spec.submodule_search_locations[0], "crypto.py")
_crypto_spec = importlib.util.spec_from_file_location("mega_crypto", _path)
mc = importlib.util.module_from_spec(_crypto_spec)
_crypto_spec.loader.exec_module(mc)

rng = random.Random(5)  # the same fixture every time


def rand32():
    return rng.randint(0, 0xFFFFFFFF)


def encrypt_file(data):
    """mega.py's Mega.upload(), without the network: the encrypted bytes and the node key (8 words)."""
    ul_key = [rand32() for _ in range(6)]
    k_str = mc.a32_to_str(ul_key[:4])
    count = Counter.new(128, initial_value=((ul_key[4] << 32) + ul_key[5]) << 64)
    aes = AES.new(k_str, AES.MODE_CTR, counter=count)
    mac_str = b"\0" * 16
    mac_encryptor = AES.new(k_str, AES.MODE_CBC, mac_str)
    iv_str = mc.a32_to_str([ul_key[4], ul_key[5], ul_key[4], ul_key[5]])
    out = b""
    pos = 0
    for chunk_start, chunk_size in mc.get_chunks(len(data)):
        chunk = data[pos:pos + chunk_size]
        pos += chunk_size
        encryptor = AES.new(k_str, AES.MODE_CBC, iv_str)
        last = 0  # where the chunk's last block starts (mega.py works this out from its loop variable)
        for i in range(0, len(chunk) - 16, 16):
            block = chunk[i:i + 16]
            encryptor.encrypt(block)
            last = i + 16
        block = chunk[last:last + 16]
        if len(block) % 16:
            block += b"\0" * (16 - (len(block) % 16))
        mac_str = mac_encryptor.encrypt(encryptor.encrypt(block))
        out += aes.encrypt(chunk)
    file_mac = mc.str_to_a32(mac_str)
    meta_mac = (file_mac[0] ^ file_mac[1], file_mac[2] ^ file_mac[3])
    key = [ul_key[0] ^ ul_key[4], ul_key[1] ^ ul_key[5], ul_key[2] ^ meta_mac[0], ul_key[3] ^ meta_mac[1],
           ul_key[4], ul_key[5], meta_mac[0], meta_mac[1]]
    return out, key, ul_key[:4]


def attrs(name, key4):
    return mc.base64_url_encode(mc.encrypt_attr({"n": name}, key4))


def main():
    folder_key = [rand32() for _ in range(4)]
    nodes = []
    files = {}
    handles = iter("R00tFold P5Folder P4GFoldr NestedFo FileAAAA FileBBBB FileCCCC FileDDDD".split())

    def folder(name, parent):
        h = next(handles)
        k = [rand32() for _ in range(4)]
        nodes.append({"h": h, "p": parent, "u": "OwnerXXXXXX", "t": 1, "a": attrs(name, k),
                      "k": "OwnerXXXXXX:" + mc.a32_to_base64(mc.encrypt_key(k, folder_key)), "ts": 1735000000})
        return h

    def file(name, parent, data, wrong_key_first=False):
        h = next(handles)
        enc, key, key4 = encrypt_file(data)
        k = "OwnerXXXXXX:" + mc.a32_to_base64(mc.encrypt_key(key, folder_key))
        if wrong_key_first:  # a key for another share first, as files uploaded on MEGA's web site can have
            k = "OtherYYYYYY:" + mc.a32_to_base64(mc.encrypt_key(key, [1, 2, 3, 4])) + "/" + k
        nodes.append({"h": h, "p": parent, "u": "OwnerXXXXXX", "t": 0, "a": attrs(name, key4), "k": k,
                      "s": len(data), "ts": 1735000000})
        files[h] = {"name": name, "encrypted": base64.b64encode(enc).decode(),
                    "sha256": hashlib.sha256(data).hexdigest(), "size": len(data)}
        return h

    root = folder("Compendium NX", "ParentOfRoot")
    p5 = folder("Persona 5", root)
    p4 = folder("Persona 4 Golden", root)
    nested = folder("Battle", p5)
    big = bytes(rng.getrandbits(8) for _ in range(0x20000 * 3 + 12345))  # several MAC chunks
    file("Life Will Change.mp3", p5, big)
    file("cover.jpg", p5, b"not a song")
    file("Beneath the Mask.ogg", p5, b"tiny", wrong_key_first=True)
    file("Reach Out To The Truth.flac", p4, bytes(rng.getrandbits(8) for _ in range(4096)))
    _ = nested

    out = {
        "note": "Made by make_fixture.py with mega.py's encryption; see there.",
        "link": "https://mega.nz/folder/FoLdEr12#" + mc.a32_to_base64(folder_key),
        "folderId": "FoLdEr12",
        "listing": [{"f": nodes, "ok": [], "s": [], "noc": 1}],
        "files": files,
    }
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "folder.json"), "w") as f:
        json.dump(out, f, indent=1)
    print("wrote folder.json:", len(nodes), "nodes")


if __name__ == "__main__":
    main()
