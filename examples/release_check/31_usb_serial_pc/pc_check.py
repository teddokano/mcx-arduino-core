#!/usr/bin/env python3
"""Release check 31, the PC side: run against a board running
31_usb_serial_pc.ino, with a cable in its MCU USB connector (and the
MCU-Link's, which powers it). macOS, Linux and Windows.

    python3 pc_check.py [port] [--no-cable]

Finds the port by itself, unless more than one such board is connected. At
the end it asks for the cable to be unplugged and plugged in again, and the
board's RGB LED shows when: blinking blue, unplug; steady blue, plug in.
--no-cable leaves that out. The LED then shows the result, green or red.

Needs pyserial (python3 -m pip install pyserial). Prints each check and
"ALL OK" or "N FAILED"; the exit status is the number of failures.
"""

import argparse
import re
import sys
import threading
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("pyserial is not installed: python3 -m pip install pyserial")

# arduino_usb_serial.cpp's USB_VID and USB_PID
USB_ID = (0x1FC9, 0x0094)

# Full-speed USB allows 2500ppm; uncorrected, an FRDM-MCXA153 was at 8000
CLOCK_PPM = 500

# These have a crystal for USB, so their core clock is left as it is
HIGH_SPEED = ("FRDM-MCXN947", "FRDM-MCXN236")

# How many times the port may come back before the cable check gives up
CABLE_TRIES = 4

# Time here is perf_counter()'s: monotonic() moves in 16ms steps on Windows

PATTERN = bytes((i * 7 + (i >> 8)) & 0xFF for i in range(65536))

fail_count = 0
high_speed = False


def check(label, ok, detail=""):
    global fail_count
    print("%s: %s%s" % (label, "OK" if ok else "FAIL", ("  (" + detail + ")") if detail else ""), flush=True)
    if not ok:
        fail_count += 1
    return ok


def ports():
    return [p.device for p in list_ports.comports() if (p.vid, p.pid) == USB_ID]


def wait_until(condition, seconds):
    end = time.perf_counter() + seconds
    while time.perf_counter() < end:
        if condition():
            return True
        time.sleep(0.05)
    return False


def open_port(name, seconds=10):
    """Open the port; after it comes back, the OS may refuse it for a moment."""
    end = time.perf_counter() + seconds
    while True:
        try:
            s = serial.Serial(name, 115200, timeout=0.1, write_timeout=10)
            break
        except (OSError, serial.SerialException):
            if time.perf_counter() > end:
                raise
            time.sleep(0.2)
    time.sleep(0.2)
    s.reset_input_buffer()
    return s


def request(s, line):
    s.write((line + "\n").encode())


def answer(s, pattern, seconds=8):
    """Read until the text matches; return the numbers in it, or None."""
    got = b""
    end = time.perf_counter() + seconds
    while time.perf_counter() < end:
        got += s.read(s.in_waiting or 1)
        m = re.search(pattern, got)
        if m:
            return [int(g) for g in m.groups()]
        got = got[-200:]
    return None


def read_bytes(s, count, idle=3.0):
    """Read count bytes, or as many as come before a pause."""
    got = bytearray()
    last = time.perf_counter()
    while len(got) < count and time.perf_counter() - last < idle:
        data = s.read(min(s.in_waiting or 1, count - len(got)))
        if data:
            got += data
            last = time.perf_counter()
    return bytes(got)


def echo(s, data, blocks):
    """Send data while a thread reads the echo; return what came back, and the KB/s."""
    back = []
    lost = []

    def read():
        try:
            back.append(read_bytes(s, len(data)))
        except (OSError, serial.SerialException) as e:
            lost.append(e)  # the port went away

    reader = threading.Thread(target=read)
    request(s, "%s%d" % ("B" if blocks else "E", len(data)))
    start = time.perf_counter()
    reader.start()
    try:
        s.write(data)
    except serial.SerialTimeoutException:
        pass
    reader.join()
    if lost:
        raise lost[0]
    return (back or [b""])[0], len(data) / (time.perf_counter() - start) / 1024


def difference(got, sent):
    if got == sent:
        return ""
    for i, (a, b) in enumerate(zip(got, sent)):
        if a != b:
            return "byte %d is 0x%02X, not 0x%02X" % (i, a, b)
    return "%d of %d bytes" % (len(got), len(sent))


def check_echo(s):
    # around the 64- and 512-byte packets, where a lost short packet shows as a stall
    for size in (1, 63, 64, 65, 127, 128, 129, 256, 257, 511, 512, 513, 1024, 65536):
        for blocks in (False, True):
            data = PATTERN[:size]
            back, rate = echo(s, data, blocks)
            detail = difference(back, data) or ("%.0f KB/s" % rate if size == 65536 else "")
            check("echo of %d bytes%s" % (size, ", in blocks" if blocks else ""), back == data, detail)


def check_echo_repeated(s):
    # A race with the USB interrupt once changed a byte or two in each 1MB
    for blocks, runs in ((False, 10), (True, 100)):
        bad = []
        for _ in range(runs):
            back, _ = echo(s, PATTERN[:32768], blocks)
            if back != PATTERN[:32768]:
                bad.append(difference(back, PATTERN[:32768]))
        check("32KB echoed %d times%s" % (runs, ", in blocks" if blocks else ""), not bad,
              "%d wrong, the first: %s" % (len(bad), bad[0]) if bad else "")


def check_board_to_pc(s):
    request(s, "T65536")
    start = time.perf_counter()
    got = read_bytes(s, 65536)
    rate = len(got) / (time.perf_counter() - start) / 1024
    check("64KB from the board", got == PATTERN, difference(got, PATTERN) or "%.0f KB/s" % rate)


def check_clock(s, label="the board's clock against the PC's USB frames"):
    request(s, "C")
    r = answer(s, rb"clock (\d+) (\d+)\r\n")
    if not r or r[0] < 2000:
        check(label, False, "no answer" if not r else "%d frames seen" % r[0])
        return
    ppm = (r[1] / (r[0] * 1000) - 1) * 1e6
    if high_speed:
        print("%s: %+.0fppm, not followed on this board" % (label, ppm), flush=True)
        return
    check(label, abs(ppm) <= CLOCK_PPM, "%+.0fppm, up to %d allowed" % (ppm, CLOCK_PPM))


def serial_number(name):
    number = next((p.serial_number for p in list_ports.comports() if p.device == name), None)
    # For a device without one, pyserial on Windows gives the ID Windows made up, as 6&1A2B3C4D&0&2
    return None if number and "&" in number else number


def check_serial_number(name, board):
    number = serial_number(name)
    if not number and board.startswith("FRDM-MCXA"):
        print("the USB serial number: SKIP  (none: right only for a preproduction chip, marked PMCXA...)", flush=True)
        return number
    check("the USB serial number", re.fullmatch("[0-9A-F]{16}", (number or "").upper()) is not None, str(number))
    return number


def check_closed_port(s, name):
    request(s, "X")
    s.flush()
    time.sleep(0.2)
    s.close()
    time.sleep(1)
    s = open_port(name)
    request(s, "R")
    r = answer(s, rb"result (\d+) (\d+)\r\n")
    if r and r[0] == 0xFFFFFFFF:
        check("write() with the port closed", False, "the board still saw it open")
    else:
        check("write() with the port closed takes nothing, at once", bool(r) and r[0] == 0 and r[1] < 1000,
              "%d bytes, %dus" % tuple(r) if r else "no answer")
    return s


def check_unread_port(s):
    request(s, "W")
    time.sleep(7)       # not reading; the board stops by itself within 6s
    request(s, "R")
    r = answer(s, rb"\nresult (\d+) (\d+)\r\n", 30)
    label = "write() with the port open but not read gives up"
    if r and r[1] == 0:
        # the system's own buffer went on taking it
        print("%s: SKIP  (this PC took all %d bytes)" % (label, r[0]), flush=True)
        return
    check(label, bool(r) and 100 <= r[1] < 200, "after %dms, at %d bytes" % (r[1], r[0]) if r else "no answer")


def check_late_read(s):
    request(s, "L20000")
    try:
        s.write(PATTERN[:20000])
    except serial.SerialTimeoutException:
        pass
    r = answer(s, rb"late (\d+) (\d+)\r\n")
    check("20000 bytes the board reads 2s late", r == [20000, 0],
          "%d came, %d wrong" % tuple(r) if r else "no answer")


def check_reopen(s, name):
    good = 0
    for _ in range(5):
        s.close()
        time.sleep(0.2)
        s = open_port(name)
        good += echo(s, PATTERN[:100], True)[0] == PATTERN[:100]
    check("the port closed and opened 5 times", good == 5, "" if good == 5 else "%d worked" % good)
    return s


def close(s):
    try:
        s.close()
    except (OSError, serial.SerialException):
        pass            # its port went away


def gone_and_back(s, name, seconds):
    """Wait for the port, still open, to go away and to come back; return its name, or None."""
    others = set(ports()) - {name}
    gone = wait_until(lambda: name not in ports(), seconds)
    close(s)
    if not gone:
        return None
    if not wait_until(lambda: set(ports()) - others, seconds):
        return None
    return (set(ports()) - others).pop()


def check_end_begin(s, name):
    request(s, "F")
    got = b""
    try:
        got = read_bytes(s, 4, 1.0)
    except (OSError, serial.SerialException):
        pass            # the port went away while it was being read
    check("flush() before end()", got == b"tail", "" if got == b"tail" else repr(got))
    name = gone_and_back(s, name, 10)
    if not check("end() takes the port away, begin() brings it back", name is not None):
        return None, None
    s = open_port(name)
    back, _ = echo(s, PATTERN[:1000], True)
    check("echo after end() and begin()", back == PATTERN[:1000], difference(back, PATTERN[:1000]))
    return s, name


def check_cable(s, name):
    others = set(ports()) - {name}
    request(s, "U")
    s.flush()
    print("\nThe blue LED blinks: unplug the cable from the MCU USB connector, not the MCU-Link's."
          "\nThe blue LED stays on: plug it in again. (60s for each)", flush=True)

    gone = wait_until(lambda: name not in ports(), 60)
    close(s)
    if not gone:
        check("the port after the cable was unplugged", False, "it didn't go")
        return None

    # A contact can bounce while the cable is moved: the port then comes
    # back, and goes away once more during the checks
    for _ in range(CABLE_TRIES):
        if not wait_until(lambda: set(ports()) - others, 60):
            check("the port after the cable was unplugged", False, "it didn't come back")
            return None
        name = (set(ports()) - others).pop()
        try:
            s = open_port(name)
            request(s, "R")
            r = answer(s, rb"result (\d+) (\d+)\r\n")
            check("the port after the cable was unplugged", True)
            check("SerialUSB is false while the cable is out", bool(r) and r[0] == 0, "" if r else "no answer")
            back, _ = echo(s, PATTERN[:32768], True)
            check("echo after the cable", back == PATTERN[:32768], difference(back, PATTERN[:32768]))
            check_clock(s, "the clock after the cable")
            return s
        except (OSError, serial.SerialException) as e:
            # pyserial on Windows gives a timeout for a port that went away too
            if isinstance(e, serial.SerialTimeoutException) and name in ports():
                raise       # the port is there, and the board doesn't read
            print("(the port went away again: did the contact bounce? Plug the cable in, and the checks start over)", flush=True)
            close(s)
            time.sleep(0.5)

    check("the port stays after the cable is plugged in", False, "it came and went %d times" % CABLE_TRIES)
    return None


def main():
    global high_speed
    parser = argparse.ArgumentParser(description="Release check 31, the PC side")
    parser.add_argument("port", nargs="?")
    parser.add_argument("--no-cable", action="store_true", help="leave out unplugging the cable")
    args = parser.parse_args()

    name = args.port
    if not name:
        found = ports()
        if not found:
            sys.exit("No SerialUSB port: is 31_usb_serial_pc running, and a cable in the MCU USB connector?")
        if len(found) > 1:
            sys.exit("More than one SerialUSB port, name one: " + ", ".join(found))
        name = found[0]

    s = open_port(name)
    request(s, "")      # ends whatever was sent before
    request(s, "I")
    end = time.perf_counter() + 3
    hello = b""
    while b"\n" not in hello and time.perf_counter() < end:
        hello += s.read(s.in_waiting or 1)
    if not hello.startswith(b"31_usb_serial_pc "):
        sys.exit("%s: no answer from 31_usb_serial_pc (got %r)" % (name, hello))
    print("%s on %s, pyserial %s on %s" % (hello.decode().strip(), name, serial.VERSION, sys.platform))

    high_speed = hello.decode().split()[1] in HIGH_SPEED

    number = check_serial_number(name, hello.decode().split()[1])

    try:
        check_echo(s)
        check_echo_repeated(s)
        check_board_to_pc(s)
        check_clock(s)
        check_late_read(s)
        s = check_closed_port(s, name)
        check_unread_port(s)
        s = check_reopen(s, name)
        s, name = check_end_begin(s, name)
        if s:
            check("the same serial number after it", serial_number(name) == number)
        if s and not args.no_cable:
            s = check_cable(s, name)
        if s:
            request(s, "D%d" % fail_count)
            s.flush()
            time.sleep(0.2)
            s.close()
    except (OSError, serial.SerialException) as e:
        check("the port", False, str(e))

    if args.no_cable:
        print("(the cable check was left out)")
    print("ALL OK" if not fail_count else "%d FAILED" % fail_count)
    return fail_count


if __name__ == "__main__":
    sys.exit(main())
