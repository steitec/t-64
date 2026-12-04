#!/usr/bin/env python3
"""Screenshot of the T-Deck display while t-64 is running (over USB).

  t64_screenshot.py [-p /dev/ttyACM0] [--scale 2] out.png

Writes the 320x240 picture (C64 screen plus top/bottom border) as PNG.
Needs pyserial (e.g. PlatformIO's Python: ~/.platformio/penv/bin/python).
"""
import argparse, struct, sys, zlib
import serial
from t64_upload import wait_line


def rgb(c565):
    r, g, b = (c565 >> 11) & 31, (c565 >> 5) & 63, c565 & 31
    return (r * 255 // 31, g * 255 // 63, b * 255 // 31)


def write_png(path, w, h, rows):
    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + bytes(r) for r in rows)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(png)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-p", "--port", default="/dev/ttyACM0")
    ap.add_argument("--scale", type=int, default=1)
    ap.add_argument("out")
    a = ap.parse_args()
    port = serial.Serial(a.port, 115200, timeout=0.5)
    port.reset_input_buffer()
    port.write(b"T64SHOT\n")
    head = []
    while not head or head[0] not in ("SHOT", "ERR"):
        head = wait_line(port).split()  # skips lines mixed with log output
    if head[0] != "SHOT":
        sys.exit("error: " + " ".join(head))
    w, h, frame = int(head[1]), int(head[2]), int(head[3])
    pal = [rgb(int(x, 16)) for x in head[4:20]]
    pix = []
    while (ans := wait_line(port)) != "END":
        if ans.startswith("D "):
            line = []
            for byte in bytes.fromhex(ans[2:]):
                line += [byte >> 4, byte & 15]
            pix.append(line)
    if len(pix) != h:
        sys.exit(f"error: got {len(pix)} of {h} lines")
    border = (240 - h) // 2
    rows = [[frame] * w] * border + pix + [[frame] * w] * border
    out = []
    for r in rows:
        line = []
        for c in r:
            line += list(pal[c]) * a.scale
        out += [line] * a.scale
    write_png(a.out, w * a.scale, len(rows) * a.scale, out)
    print(f"{a.out}: {w * a.scale}x{len(rows) * a.scale}")


if __name__ == "__main__":
    main()
