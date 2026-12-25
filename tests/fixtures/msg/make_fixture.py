#!/usr/bin/env python3
# Makes the message script fixtures the tests read: .bmd files laid out byte for byte as Atlus Script Tools'
# MessageScriptBinaryBuilder lays them out (a port of it), and a .bf with one inside. Run from this folder:
#   python3 make_fixture.py
import json, struct

HDR = 32

def func(table, index, *args):
    """A function token, as MessageScriptBinaryBuilder.ProcessFunctionToken writes it (version 1)."""
    out = bytes([0xF0 | ((len(args) + 1) & 0x0F), ((table & 7) << 5) | (index & 0x1F)])
    for a in args:
        out += bytes([((a & 0xFF) + 1) & 0xFF, (((a & 0xFF00) >> 8) + 1) & 0xFF])
    return out

def glyph(index):
    """A character by its charset index, as AtlusEncoding writes it."""
    if index < 0x80:
        return bytes([index])
    g = index + 0x60
    return bytes([0x80 | (g // 0x80 - 1), g % 0x80 + 0x80])

def reloc_encode(locs, base=HDR):
    out = bytearray()
    prev = 0
    i = 0
    while i < len(locs):
        run = 0
        while i + run < len(locs) and locs[i + run] - base == prev + 4 * (run + 1):
            run += 1
        if run < 2:
            r = locs[i] - prev - base
            if r & 1 == 0 and (r >> 1) <= 0xFF:
                out.append(r >> 1)
            else:
                out += bytes([((r & 0xFF) + 1) & 0xFF, (r & 0xFF00) >> 8])
            prev += r
            i += 1
            continue
        while run >= 2:
            c = min(run, 33)
            out.append(((c - 2) << 3) | 7)
            prev += c * 4
            run -= c
            i += c
    return bytes(out)

def share(rel, loc, tsize, tbo, sh):
    out = []
    for i, r in enumerate(rel):
        if i == len(sh['pages']):
            sh['pages'].append(loc + r)
        out.append(sh['pages'][i])
    if len(rel) == len(sh['pages']):
        sh['pages'].append(loc + tbo + tsize - 1)
    return out

def build(dialogs, speakers, user_id=0, be=True):
    E = '>' if be else '<'
    pos = HDR
    locs = []
    for _ in dialogs:
        pos += 4
        locs.append(pos)
        pos += 4
    speaker_header = pos
    locs.append(pos)
    pos += 16
    first = {}
    laid = []
    for d in dialogs:
        pos = (pos + 3) & ~3
        loc = pos - HDR
        sh = first.get(d['name'])
        if sh is None:
            sh = {'addr': loc, 'pages': []}
            first[d['name']] = sh
        if d['kind'] == 'msg':
            pages = d['pages']
            text = b''.join(pages) + (b'\0' if pages else b'')
            tbo = 0x1C + len(pages) * 4 + 4
            rel, cur = [], tbo
            for p in pages:
                rel.append(cur)
                cur += len(p)
            pos += 0x1C
            addrs = []
            if pages:
                addrs = share(rel, loc, len(text), tbo, sh)
                for _ in addrs:
                    locs.append(pos)
                    pos += 4
                pos += 4 + len(text)
            sp = d.get('speaker')
            if sp is None:
                sid = 0 if not pages else 0xFFFF
            elif isinstance(sp, int):
                sid = sp
            else:
                sid = 0x8000 | sp[1]
            laid.append((d, loc, sh['addr'], addrs, text, sid))
        else:
            opts = d['options']
            text = b''.join(o + b'\0' for o in opts) + b'\0'
            tbo = 0x20 + len(opts) * 4 + 4
            rel, cur = [], tbo
            for o in opts:
                rel.append(cur)
                cur += len(o) + 1
            pos += 0x20
            addrs = share(rel, loc, len(text), tbo, sh)
            for _ in addrs:
                locs.append(pos)
                pos += 4
            pos += 4 + len(text)
            laid.append((d, loc, sh['addr'], addrs, text, 0))
    pos = (pos + 3) & ~3
    names_off = pos - HDR
    name_fields = []
    for _ in speakers:
        locs.append(pos)
        name_fields.append(pos)
        pos += 4
    name_offs = []
    for s in speakers:
        name_offs.append(pos - HDR)
        pos += len(s) + 1
    pos = (pos + 3) & ~3
    reloc_off = pos
    table = reloc_encode(locs)
    size = reloc_off + len(table)
    b = bytearray(size)
    struct.pack_into(E + 'BBhi4siiiiBBh', b, 0, 7, 0, user_id, size, b'1GSM' if be else b'MSG1', 0, reloc_off,
                     len(table), len(dialogs), 0, 0, 2)
    for i, (d, loc, haddr, addrs, text, sid) in enumerate(laid):
        struct.pack_into(E + 'ii', b, HDR + i * 8, 0 if d['kind'] == 'msg' else 1, haddr)
    struct.pack_into(E + 'iiii', b, speaker_header, names_off, len(speakers), 0, 0)
    for d, loc, haddr, addrs, text, sid in laid:
        at = HDR + loc
        name = d['name'].encode()[:24].ljust(24, b'\0')
        b[at:at + 24] = name
        if d['kind'] == 'msg':
            struct.pack_into(E + 'hH', b, at + 24, len(d['pages']), sid)
            if d['pages']:
                p = at + 0x1C
                for a in addrs:
                    struct.pack_into(E + 'i', b, p, a)
                    p += 4
                struct.pack_into(E + 'i', b, p, len(text))
                b[p + 4:p + 4 + len(text)] = text
        else:
            struct.pack_into(E + 'hhhh', b, at + 24, 0, len(d['options']), d.get('pattern', 0), 0)
            p = at + 0x20
            for a in addrs:
                struct.pack_into(E + 'i', b, p, a)
                p += 4
            struct.pack_into(E + 'i', b, p, len(text))
            b[p + 4:p + 4 + len(text)] = text
    for f, o in zip(name_fields, name_offs):
        struct.pack_into(E + 'i', b, f, o)
    for s, o in zip(speakers, name_offs):
        b[HDR + o:HDR + o + len(s)] = s
    b[reloc_off:reloc_off + len(table)] = table
    return bytes(b)

def bf(sections, be=True):
    """A flow script with the given (type, element size, data) sections, one after another."""
    E = '>' if be else '<'
    start = HDR + 16 * len(sections)
    heads, body, at = b'', b'', start
    for t, es, data in sections:
        heads += struct.pack(E + 'iiii', t, es, len(data) // es, at)
        body += data
        at += len(data)
    head = struct.pack(E + 'BBhi4siihhhhi', 0, 0, 0, at, b'FLW0', 0, len(sections), 2, 0, 1 if be else 0, 0, 0)
    return head + heads + body

def label(name, index):
    return name.encode().ljust(24, b'\0') + struct.pack('>ii', index, 0)

# The game's file in English, the same in Spanish, and a mod's change to the English one.
en = [
    {'kind': 'msg', 'name': 'MSG_000', 'speaker': 0, 'pages': [b'Hello, ' + func(0, 1, 2) + b'\nfriend.', b'Bye' + glyph(317)]},
    {'kind': 'msg', 'name': 'MSG_001', 'speaker': 1, 'pages': [b'Lunch?']},
    {'kind': 'sel', 'name': 'SEL_000', 'pattern': 1, 'options': [b'Yes', b'No', b'Maybe']},
    {'kind': 'msg', 'name': 'MSG_002', 'speaker': ('var', 3), 'pages': [b'Some ' + func(2, 4, 300, 1) + b' text.']},
    {'kind': 'msg', 'name': 'MSG_003', 'pages': []},
]
en_speakers = [b'Morgana', b'Student']
es = [
    {'kind': 'msg', 'name': 'MSG_000', 'speaker': 0, 'pages': [b'Hola, ' + func(0, 1, 2) + b'\namigo.', b'Adi' + glyph(584) + b's' + glyph(317)]},
    {'kind': 'msg', 'name': 'MSG_001', 'speaker': 1, 'pages': [b'' + glyph(533) + b'Comemos?']},
    {'kind': 'sel', 'name': 'SEL_000', 'pattern': 1, 'options': [b'S' + glyph(578), b'No', b'Quiz' + glyph(566)]},
    {'kind': 'msg', 'name': 'MSG_002', 'speaker': ('var', 3), 'pages': [b'Un ' + func(2, 4, 300, 1) + b' texto.']},
    {'kind': 'msg', 'name': 'MSG_003', 'pages': []},
]
es_speakers = [b'Morgana', b'Estudiante']
mod = [dict(d) for d in en]
mod[1] = {'kind': 'msg', 'name': 'MSG_001', 'speaker': 1, 'pages': [b'Ramen?', b'My treat.']}
mod.append({'kind': 'msg', 'name': 'MOD_NEW', 'speaker': 0, 'pages': [b'A new line.']})
# Another mod's change to the same file.
mod2 = [dict(d) for d in en]
mod2[2] = {'kind': 'sel', 'name': 'SEL_000', 'pattern': 1, 'options': [b'Sure', b'Nope', b'Maybe']}
# A Spanish mod's change (for the English game).
mod_es = [dict(d) for d in es]
mod_es[1] = {'kind': 'msg', 'name': 'MSG_001', 'speaker': 1, 'pages': [glyph(533) + b'Ramen? Invito ' + glyph(574) + b'l.']}
# Two dialogs with one name: Atlus Script Tools points the second's header at the first.
dup = [
    {'kind': 'msg', 'name': 'SAME', 'pages': [b'First']},
    {'kind': 'msg', 'name': 'OTHER', 'pages': [b'Between']},
    {'kind': 'msg', 'name': 'SAME', 'pages': [b'Second', b'More']},
]

files = {
    'en.bmd': build(en, en_speakers),
    'es.bmd': build(es, es_speakers),
    'mod.bmd': build(mod, en_speakers),
    'mod2.bmd': build(mod2, en_speakers),
    'mod_es.bmd': build(mod_es, es_speakers),
    'en_le.bmd': build(en, en_speakers, user_id=3, be=False),
    'dup.bmd': build(dup, []),
}
code = bytes(range(64)) * 2
strings = b'proc_a\0proc_b\0'
for name, msgs in (('en.bf', 'en.bmd'), ('es.bf', 'es.bmd'), ('mod.bf', 'mod.bmd')):
    files[name] = bf([(0, 32, label('proc_a', 0) + label('proc_b', 4)), (1, 32, b''), (2, 4, code),
                      (3, 1, files[msgs]), (4, 1, strings)])
for n, data in files.items():
    open(n, 'wb').write(data)
print('wrote', ', '.join(sorted(files)))
