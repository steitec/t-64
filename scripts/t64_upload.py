#!/usr/bin/env python3
"""Copy games (.d64 disks, .crt cartridges, .t64 tapes) to the T-Deck SD card over USB while t-64 is running.

  t64_upload.py [-p /dev/ttyACM0] put FILE...   copy files into /c64/
  t64_upload.py [-p /dev/ttyACM0] ls            list /c64/
  t64_upload.py [-p /dev/ttyACM0] rm NAME...    delete files in /c64/

Needs pyserial (e.g. PlatformIO's Python: ~/.platformio/penv/bin/python).
"""
import argparse, os, sys, time, zlib
import serial


def wait_line(port, prefix="T64:", timeout=10.0):
    end = time.time() + timeout
    buf = b""
    while time.time() < end:
        c = port.read(1)
        if not c:
            continue
        if c == b"\n":
            line = buf.decode(errors="replace").strip()
            buf = b""
            if line.startswith(prefix):
                return line[len(prefix):]
        else:
            buf += c
    raise TimeoutError("no answer from t-64 (is it running?)")


def put(port, path):
    name = os.path.basename(path)
    data = open(path, "rb").read()
    crc = zlib.crc32(data) & 0xFFFFFFFF
    port.reset_input_buffer()
    port.write(f"T64PUT {len(data)} {crc:08x} {name}\n".encode())
    ans = wait_line(port)
    if ans != "READY":
        raise RuntimeError(f"{name}: {ans}")
    t = time.time()
    for i in range(0, len(data), 4096):
        port.write(data[i:i + 4096])
        if i + 4096 < len(data):
            ans = wait_line(port)
            if not ans.startswith("ACK"):
                raise RuntimeError(f"{name}: {ans}")
    ans = wait_line(port, timeout=30)
    if ans != "OK":
        raise RuntimeError(f"{name}: {ans}")
    print(f"{name}: {len(data)} bytes in {time.time() - t:.1f} s")


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-p", "--port", default="/dev/ttyACM0")
    ap.add_argument("cmd", choices=["put", "ls", "rm"])
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    # default DTR/RTS handling: changing them on open resets the ESP32-S3
    port = serial.Serial(a.port, 115200, timeout=0.5)
    if a.cmd == "put":
        for f in a.files:
            put(port, f)
    elif a.cmd == "ls":
        port.reset_input_buffer()
        port.write(b"T64LS\n")
        bad = 0
        while (ans := wait_line(port)) != "END":
            # USB serial sometimes drops bytes: skip lines that do not parse
            parts = ans.split(" ", 2)
            if len(parts) != 3 or parts[0] != "F" or not parts[1].isdigit():
                bad += 1
                continue
            print(f"{int(parts[1]):>8}  {parts[2]}")
        if bad:
            print(f"({bad} garbled line(s) skipped, run ls again for them)",
                  file=sys.stderr)
    else:
        for n in a.files:
            port.reset_input_buffer()
            port.write(f"T64RM {n}\n".encode())
            print(n, wait_line(port))


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, TimeoutError) as e:
        sys.exit(f"error: {e}")
