#!/usr/bin/env python3
"""PC side of usb_echo.ino (macOS and Linux, no modules to install).

    host_test.py /dev/cu.usbmodemXXXX      the port of J8, not the MCU-Link's
"""
import os, random, select, sys, termios, time, tty

def open_port(path):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    tty.setraw(fd)
    time.sleep(0.2)
    termios.tcflush(fd, termios.TCIOFLUSH)
    return fd

def transfer(fd, out, want, idle=2.0):
    """Sends out while reading, until want bytes are back or nothing moves."""
    got, sent, last = bytearray(), 0, time.monotonic()
    while (len(got) < want or sent < len(out)) and time.monotonic() - last < idle:
        r, w, _ = select.select([fd], [fd] if sent < len(out) else [], [], 0.1)
        if r:
            data = os.read(fd, 4096)
            got += data
            if data:
                last = time.monotonic()
        if w:
            n = os.write(fd, out[sent:sent + 256])
            sent += n
            if n:
                last = time.monotonic()
    return bytes(got)

def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + (": " + detail if detail else ""))
    return ok

def main():
    path, ok = sys.argv[1], True
    fd = open_port(path)
    rng = random.Random(1)
    os.write(fd, b"e")
    # around the 64-byte packet: a lost zero-length packet shows as a stall
    for size in (1, 63, 64, 65, 127, 128, 129, 256, 65536):
        data = bytes(rng.choice([b for b in range(256) if b != 0x7E]) for _ in range(size))
        start = time.monotonic()
        back = transfer(fd, data, size)
        rate = size / (time.monotonic() - start) / 1024
        ok &= check(f"echo {size}", back == data, f"{len(back)} bytes back, {rate:.0f} KB/s")
    os.write(fd, b"~")
    time.sleep(0.1)
    start = time.monotonic()
    back = transfer(fd, b"t", 65536)
    rate = len(back) / (time.monotonic() - start) / 1024
    ok &= check("board to PC 64 KB", back == bytes(range(256)) * 256, f"{len(back)} bytes, {rate:.0f} KB/s")
    for i in range(3):
        os.write(fd, b"c")
        line, end = b"", time.monotonic() + 5
        while not line.endswith(b"\n") and time.monotonic() < end:
            if select.select([fd], [], [], 0.1)[0]:
                line += os.read(fd, 256)
        ok &= check("clock", b"ppm" in line, line.decode(errors="replace").strip())
    for i in range(5):
        os.close(fd)
        time.sleep(0.2)
        fd = open_port(path)
        os.write(fd, b"e")
        back = transfer(fd, b"again", 5)
        os.write(fd, b"~")
        ok &= check(f"reopen {i + 1}", back == b"again")
    os.close(fd)
    return 0 if ok else 1

sys.exit(main())
