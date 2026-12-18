#!/usr/bin/env python3
"""probe_clock.py <J8's port> <commands>: sends usb_echo.ino's one-letter
commands (c, p, h, o) in turn and prints each line that comes back; B
times the block echo, E the byte echo."""
import os, random, select, sys, time
sys.argv, argv = [sys.argv[0], sys.argv[1]], sys.argv
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "host_test.py")).read().replace("sys.exit(main())", "")
exec(src)
fd = open_port(argv[1])
for c in argv[2]:
    if c == "u":
        os.write(fd, b"u")
        os.close(fd)
        end = time.monotonic() + 15
        while os.path.exists(argv[1]) and time.monotonic() < end:
            time.sleep(0.02)
        while not os.path.exists(argv[1]) and time.monotonic() < end:
            time.sleep(0.02)
        print("u back on the bus:", os.path.exists(argv[1]), flush=True)
        fd = open_port(argv[1])
        continue
    if c in "BE":
        os.write(fd, b"b" if c == "B" else b"e")
        data = bytes(random.randrange(0x7E) for _ in range(65536))
        start = time.monotonic()
        back = transfer(fd, data, len(data))
        print(c, "ok" if back == data else "MISMATCH", f"{len(back) / (time.monotonic() - start) / 1024:.0f} KB/s", flush=True)
        os.write(fd, b"~")
        time.sleep(0.1)
        continue
    os.write(fd, c.encode())
    line, end = b"", time.monotonic() + 5
    while not line.endswith(b"\n") and time.monotonic() < end:
        if select.select([fd], [], [], 0.1)[0]:
            line += os.read(fd, 256)
    print(c, line.decode(errors="replace").strip() or "NO ANSWER", flush=True)
