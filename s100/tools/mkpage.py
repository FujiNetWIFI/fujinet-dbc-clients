#!/usr/bin/env python3
"""mkpage.py -- assemble the boot page and find the bytes the card patches.

    mkpage.py <outdir> <bootpage.asm>

The page is assembled twice, for page FFh / pipe A0h (the firmware's S100_REF_* values) and
for FEh / A4h; every byte that moved by -1 is a page site, by +4 a pipe site, and anything
else is an error. Writes bootpage.bin, the FFh / A0h assembly padded to 256 bytes, and
bootpage.sites, a "page N" or "pipe N" line per site, from which the firmware makes
s100_bootpage.h.
"""
import os
import re
import subprocess
import sys
import tempfile

Z80ASM = os.environ.get("Z80ASM", "z88dk-z80asm")


def assemble(src, page, pipe, tmp):
    text = open(src).read()
    text = re.sub(r"^PAGE\s+EQU\s+\S+", "PAGE    EQU     0%02X00h" % page, text, flags=re.M)
    text = re.sub(r"^PIPE\s+EQU\s+\S+", "PIPE    EQU     0%02Xh" % pipe, text, flags=re.M)
    asm = os.path.join(tmp, "page%02x.asm" % page)
    open(asm, "w").write(text)
    out = os.path.join(tmp, "page%02x.bin" % page)
    subprocess.run([Z80ASM, "-m8080", "-b", "-o" + out, asm], check=True)
    data = open(out, "rb").read()
    if len(data) > 256:
        sys.exit("mkpage: the boot page is %d bytes, over 256" % len(data))
    return data + bytes(256 - len(data))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    out, src = sys.argv[1:]
    with tempfile.TemporaryDirectory() as tmp:
        ref = assemble(src, 0xFF, 0xA0, tmp)
        alt = assemble(src, 0xFE, 0xA4, tmp)
    sites = []
    for offset, (ref_byte, alt_byte) in enumerate(zip(ref, alt)):
        moved = (alt_byte - ref_byte) & 0xFF
        if moved == 0:
            continue
        if moved == 0xFF:
            sites.append("page %d" % offset)
        elif moved == 4:
            sites.append("pipe %d" % offset)
        else:
            sys.exit("mkpage: byte %d moved by %d, neither page nor pipe" % (offset, moved))

    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "bootpage.bin"), "wb") as page_file:
        page_file.write(ref)
    with open(os.path.join(out, "bootpage.sites"), "w") as sites_file:
        sites_file.write("".join(site + "\n" for site in sites))
    print("mkpage: %d patch sites" % len(sites))


if __name__ == "__main__":
    main()
