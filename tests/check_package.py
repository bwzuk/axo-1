#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""check_package.py PACKAGE.fwsc APP.bin [BACKUP.bin]: unpack an update package as the FM-1 would, check every
checksum, and compare the program inside with the build's. With a 1 MB flash backup, the same reading of it proves
the reader (its key, its layout)."""
import struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import fm1pkg_make as M
ok = True
def check(what, good, more=""):
    global ok
    ok &= bool(good); print("  ok  " if good else "  FAIL", what, more)
def ent(b): b = bytearray(b); return struct.unpack_from("<HHIIBBH", b, 0) + (bytes(b[16:32]).split(b"\0")[0],)      # head crc, data crc, offset, size, flags, resvd, index, name
def app_area(flash, name):
    a = bytearray(flash[0x4000:0x93000]); M.sfc(a, 0, len(a), 0, M.KEY)
    h = ent(a[0:32]); size = h[3]
    check(f"{name}: the app area decrypts with the chip's key", h[7].startswith(b"app_area_head"), h[7].decode("latin1"))
    if not h[7].startswith(b"app_area_head"): return None
    check(f"{name}: its header's checksum", M.crc16(a[2:32]) == h[0]); check(f"{name}: its contents' checksum", M.crc16(a[32:size]) == h[1])
    for i in range(32, 0x120, 32):
        e = ent(a[i:i + 32])
        if e[7] == b"app.bin": d = bytes(a[e[2]:e[2] + e[3]]); check(f"{name}: app.bin's checksum", M.crc16(d) == e[1], f"{e[3]} B"); return d
raw, app = Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]).read_bytes()
prod = "".join(chr((raw[i * 48 + 47] - i - 1) & 255) for i in range(20) if raw[i * 48 + 47] != 0x7D)
img = b"".join(raw[i * 48:i * 48 + 47] for i in range(20)) + raw[960:]
h = bytearray(img[:0x40]); M.enc(h, 0, 0x40); n = struct.unpack_from("<H", h, 8)[0]; lst = img[0x40:0x40 + 0x50 * n]
check("the package's header", M.crc16(h[2:]) == struct.unpack_from("<H", h, 0)[0], f"identity {prod}, {n} files, chip {bytes(h[16:22]).decode()}")
check("its length", struct.unpack_from("<I", h, 4)[0] == len(img)); check("its list", M.crc16(lst) == struct.unpack_from("<H", h, 2)[0])
for i in range(n):
    e = bytearray(lst[i * 0x50:(i + 1) * 0x50]); M.enc(e, 0, 0x50); _, _, crc, _, off, size, _ = struct.unpack_from("<HHHHIII", e, 0); name = bytes(e[0x40:]).split(b"\0")[0].decode(); d = img[off:off + size]
    check(name, M.crc16(d) == crc, f"{size} B")
    if name == "flash.bin": a = app_area(d, "package"); check("the program inside is the build", a and a[:len(app)] == app and not a[len(app):].strip(b"\xff"), f"{len(app)} B")
if len(sys.argv) > 3: app_area(Path(sys.argv[3]).read_bytes(), "backup")
sys.exit(not ok)
