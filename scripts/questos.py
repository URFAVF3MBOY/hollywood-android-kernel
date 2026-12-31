#!/usr/bin/env python3
import gzip
import os
import struct
import sys


def stock_files(path):
    b = open(path, "rb").read()
    ksize, _, rsize = struct.unpack_from("<3I", b, 8)
    page = struct.unpack_from("<I", b, 36)[0]
    start = page * (1 + (ksize + page - 1) // page)
    r = gzip.decompress(b[start:start + rsize])
    p = 0
    while True:
        h = [int(r[p + 6 + i * 8:p + 14 + i * 8], 16) for i in range(13)]
        name = r[p + 110:p + 110 + h[11] - 1].decode()
        q = (p + 110 + h[11] + 3) & ~3
        if name == "TRAILER!!!":
            return
        yield name, h[1], r[q:q + h[6]]
        p = (q + h[6] + 3) & ~3


def main():
    stock, busybox, out = sys.argv[1:4]
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "questos")
    files = {}
    for name, mode, data in stock_files(stock):
        files["init.android" if name == "init" else name] = (mode, data)

    def add(name, path, mode):
        files[name] = (mode, open(path, "rb").read())

    files.setdefault("bin", (0o40755, b""))
    add("bin/busybox", busybox, 0o100755)
    add("init", os.path.join(here, "init"), 0o100755)
    add("dbg.sh", os.path.join(here, "dbg.sh"), 0o100755)
    add("fstab.hollywood", os.path.join(here, "fstab.stage1"), 0o100644)
    add("fstab.stage2", os.path.join(here, "fstab.stage2"), 0o100644)
    files.pop("fstab.persist", None)

    o = bytearray()
    for ino, (name, (mode, data)) in enumerate([*files.items(), ("TRAILER!!!", (0, b""))], 1):
        head = "070701" + "".join("%08x" % v for v in (ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(name) + 1, 0))
        o += head.encode() + name.encode() + b"\0"
        o += bytes(-len(o) % 4) + data
        o += bytes(-len(o) % 4)
    with open(out, "wb") as f:
        f.write(gzip.compress(bytes(o), 9))


if __name__ == "__main__":
    main()
