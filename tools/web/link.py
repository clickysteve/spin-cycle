#!/usr/bin/env python3
"""Turns one WebAssembly object file into a module a page can load:  link.py <in.o> <out.wasm>

Apple's clang can compile for the web but comes without a linker. One object file on its own is nearly a module already:
its addresses are right as they stand. It only lacks a list of what it exports. That is in its symbol table, so this copies
the functions called web_* over, and drops the parts meant for a linker.
"""
import sys
def read(b, i):
    v = s = 0
    while True:
        c = b[i]; i += 1; v |= (c & 127) << s; s += 7
        if c < 128: return v, i
def num(v):
    o = bytearray()
    while True:
        c = v & 127; v >>= 7; o.append(c | (128 if v else 0))
        if not v: return bytes(o)
def text(b, i): n, i = read(b, i); return b[i:i + n].decode(), i + n
b = open(sys.argv[1], "rb").read(); assert b[:8] == b"\0asm\1\0\0\0"; i = 8; sections = []; exports = []
while i < len(b): kind = b[i]; n, i = read(b, i + 1); sections.append((kind, b[i:i + n])); i += n
for kind, s in sections:
    if kind: continue
    name, j = text(s, 0)
    if name != "linking": continue
    _, j = read(s, j)
    while j < len(s):
        part = s[j]; n, j = read(s, j + 1); end = j + n
        if part == 8:   # the symbol table
            count, k = read(s, j)
            for _ in range(count):
                what = s[k]; flags, k = read(s, k + 1)
                if what in (0, 2, 4, 5):
                    index, k = read(s, k)
                    if not flags & 0x10 or flags & 0x40:
                        called, k = text(s, k)
                        if what == 0 and called.startswith("web_"): exports.append((called, index))
                elif what == 1:
                    _, k = text(s, k)
                    if not flags & 0x10:
                        for _ in range(3): _, k = read(s, k)
                else: _, k = read(s, k)
        j = end
assert exports, "nothing to export"
body = num(len(exports)) + b"".join(num(len(n)) + n.encode() + b"\0" + num(f) for n, f in exports)
out = bytearray(b[:8]); done = False
for kind, s in sections:
    if kind == 0: continue
    if not done and kind in (8, 9, 10, 11, 12): out += b"\7" + num(len(body)) + body; done = True   # goes before start, elements, data count, code and data
    out += bytes([kind]) + num(len(s)) + s
open(sys.argv[2], "wb").write(out); print(f"{sys.argv[2]}: {len(out) // 1024} KB, {len(exports)} functions")
