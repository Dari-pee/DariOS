#!/usr/bin/env python3
"""
Pack a directory into a cpio "newc" archive for DAMP DOS-32 (init.cpio).

    python tools/mkcpio.py initrd init.cpio

Needs only Python 3, no cpio binary (so it also works on plain Windows).
The archive is padded with zeros to a multiple of 512 bytes so it can be
appended to the disk image sector-for-sector, and the script prints the
sector count to pass to the assembler as -DBLOB_SECTORS=<n>.
"""
import os
import re
import sys

MAX_SECTORS = 256            # stage2 stages the blob in 0x60000-0x7FFFF (128 KiB)
FAT83 = re.compile(r'^[A-Z0-9$%\'\-_@~`!(){}^#&]{1,8}(\.[A-Z0-9$%\'\-_@~`!(){}^#&]{1,3})?$')


def header(ino, mode, nlink, size, name_len):
    fields = [ino, mode, 0, 0, nlink, 0, size, 0, 0, 0, 0, name_len, 0]
    return b"070701" + b"".join(b"%08X" % f for f in fields)


def pad4(buf):
    return b"\0" * (-len(buf) % 4)


def entry(ino, mode, nlink, name, data=b""):
    nm = name.encode("ascii") + b"\0"
    out = header(ino, mode, nlink, len(data), len(nm)) + nm
    out += pad4(out)                   # data starts on a 4-byte boundary
    out += data
    out += pad4(out)
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: mkcpio.py <source-dir> <output.cpio>")
    src, dst = sys.argv[1], sys.argv[2]
    if not os.path.isdir(src):
        sys.exit(f"mkcpio: {src} is not a directory")

    blob = bytearray()
    ino = 1
    warned = False

    for root, dirs, files in os.walk(src):
        dirs.sort()
        rel_root = os.path.relpath(root, src).replace(os.sep, "/")
        items = [(d, True) for d in dirs] + [(f, False) for f in sorted(files)]
        for name, is_dir in items:
            rel = name if rel_root == "." else f"{rel_root}/{name}"
            if not all(FAT83.match(part) for part in rel.split("/")):
                print(f"mkcpio: warning: '{rel}' is not an upper-case 8.3 name; "
                      "the kernel (FatFs, no LFN) will refuse it", file=sys.stderr)
                warned = True
            if is_dir:
                blob += entry(ino, 0o040755, 2, rel)
            else:
                with open(os.path.join(root, name), "rb") as fh:
                    blob += entry(ino, 0o100644, 1, rel, fh.read())
            ino += 1

    blob += entry(0, 0, 1, "TRAILER!!!")
    blob += b"\0" * (-len(blob) % 512)

    sectors = len(blob) // 512
    if sectors > MAX_SECTORS:
        sys.exit(f"mkcpio: archive is {sectors} sectors; the bootloader can load at most {MAX_SECTORS} (128 KiB)")

    with open(dst, "wb") as fh:
        fh.write(blob)
    print(f"{dst}: {ino - 1} entries, {len(blob)} bytes, {sectors} sectors"
          f"{' (with warnings)' if warned else ''}")
    print(f"assemble with: -DBLOB_SECTORS={sectors}")


if __name__ == "__main__":
    main()
