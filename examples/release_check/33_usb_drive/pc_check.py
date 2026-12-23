#!/usr/bin/env python3
"""Release check 33, the PC side: run against a board running
33_usb_drive.ino, with a cable in its MCU USB connector (and the MCU-Link's,
which powers it). macOS, Linux and Windows.

    python3 pc_check.py [--format] [port]

Finds the port by itself, unless more than one such board is connected, and
the drive by a file the board writes on it. The system has to mount the drive
by itself, as desktops do. It needs some free room on the drive, and says so
when there isn't enough: --format makes it, by erasing everything on the drive
(on FRDM-MCXA153, on the SD card). Takes about half a minute, more with an SD card.

Needs pyserial (python3 -m pip install pyserial). Prints each check and
"ALL OK" or "N FAILED"; the exit status is the number of failures.
"""

import glob
import os
import random
import re
import string
import subprocess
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

FOLDER = "check33"
MOUNT_SECONDS = 60      # an SD card takes macOS some 15s

fail_count = 0


def check(label, ok, detail=""):
    global fail_count
    print("%s: %s%s" % (label, "OK" if ok else "FAIL", ("  (" + str(detail) + ")") if detail != "" else ""), flush=True)
    if not ok:
        fail_count += 1
    return ok


def pattern(size, seed):
    return bytes((i * 7 + (i >> 8) + seed * 31) & 0xFF for i in range(size))


def ports():
    return [p.device for p in list_ports.comports() if (p.vid, p.pid) == USB_ID]


def wait_until(condition, seconds):
    end = time.perf_counter() + seconds
    while time.perf_counter() < end:
        result = condition()
        if result:
            return result
        time.sleep(0.1)
    return None


class Board:
    """The sketch's requests, over SerialUSB."""

    def __init__(self, name):
        self.others = set(ports()) - {name}
        self.name = name
        self.open()

    def open(self, seconds=15):
        """Open the port; after it comes back, the OS may refuse it for a moment."""
        end = time.perf_counter() + seconds
        while True:
            try:
                names = set(ports()) - self.others
                if names:
                    self.name = names.pop()
                self.port = serial.Serial(self.name, 115200, timeout=0.1, write_timeout=10)
                break
            except (OSError, serial.SerialException):
                if time.perf_counter() > end:
                    raise
                time.sleep(0.2)
        time.sleep(0.3)
        self.port.reset_input_buffer()

    def close(self):
        try:
            self.port.close()
        except (OSError, serial.SerialException):
            pass        # its port went away

    def send(self, line):
        self.port.write((line + "\n").encode())
        self.port.flush()

    def ask(self, line, seconds=30, show=False):
        """Send a request; return the numbers of its answer, or None."""
        self.send(line)
        got = b""
        end = time.perf_counter() + seconds
        while time.perf_counter() < end:
            got += self.port.readline()
            if not got.endswith(b"\n"):
                continue
            text = got.decode(errors="replace").strip()
            got = b""
            m = re.fullmatch(r"= (\d+) (\d+)", text)
            if m:
                return int(m.group(1)), int(m.group(2))
            if show and text:
                print("the sketch, " + text, flush=True)
        return None

    def hello(self):
        self.send("")   # ends whatever was sent before
        time.sleep(0.2)
        self.port.reset_input_buffer()
        self.send("I")
        end = time.perf_counter() + 5
        got = b""
        while time.perf_counter() < end and not got.endswith(b"\n"):
            got += self.port.readline()
        return got.decode(errors="replace").strip()


def find_drive(number):
    """The path of the mounted drive with the board's id.txt on it, or None."""
    if sys.platform == "win32":
        roots = [c + ":\\" for c in string.ascii_uppercase[2:]]
    elif sys.platform == "darwin":
        roots = glob.glob("/Volumes/*")
    else:
        roots = glob.glob("/media/*/*") + glob.glob("/run/media/*/*") + glob.glob("/media/*") + glob.glob("/mnt/*")
    for root in roots:
        try:
            with open(os.path.join(root, FOLDER, "id.txt")) as f:
                if f.read() == str(number):
                    return root
        except OSError:
            pass
    return None


def run(*command):
    try:
        return subprocess.run(command, capture_output=True, text=True, timeout=60).returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False


def give_back(board, drive):
    """Eject the drive (on Linux, unmount it), so that all the PC has for it is written."""
    if sys.platform == "darwin":
        done = wait_until(lambda: run("diskutil", "eject", drive), 30)
    elif sys.platform == "win32":
        run("powershell", "-NoProfile", "-Command",
            "(New-Object -ComObject Shell.Application).Namespace(17).ParseName('%s').InvokeVerb('Eject'); Start-Sleep 3" % drive[:2])
        done = True
    else:
        with open("/proc/mounts") as f:
            device = next((l.split()[0] for l in f if l.split()[1].replace("\\040", " ") == drive), "")
        done = wait_until(lambda: run("udisksctl", "unmount", "-b", device) or run("umount", drive), 30)
        return check("the drive unmounted", bool(done))

    # The board is told when a drive is ejected
    if done and wait_until(lambda: board.ask("P") == (0, 0), 10):
        return check("the drive ejected", True)
    print("\nEject the drive %s on this PC now, as before unplugging it. (60s)" % drive, flush=True)
    return check("the drive ejected", bool(wait_until(lambda: board.ask("P") == (0, 0), 60)))


def read(path):
    try:
        with open(path, "rb") as f:
            return f.read()
    except OSError as e:
        return str(e).encode()


def write_files(folder, files, errors):
    try:
        for name, data in files.items():
            with open(os.path.join(folder, name), "wb") as f:
                f.write(data)
                f.flush()
                os.fsync(f.fileno())
    except OSError as e:
        errors.append(e)


def main():
    args = sys.argv[1:]
    erase = "--format" in args
    if erase:
        args.remove("--format")
    if args:
        name = args[0]
    else:
        found = ports()
        if not found:
            sys.exit("No SerialUSB port: is 33_usb_drive running, and a cable in the MCU USB connector?")
        if len(found) > 1:
            sys.exit("More than one SerialUSB port, name one: " + ", ".join(found))
        name = found[0]

    board = Board(name)
    hello = board.hello()
    if not hello.startswith("33_usb_drive "):
        sys.exit("%s: no answer from 33_usb_drive (got %r)" % (name, hello))
    print("%s on %s, %s" % (hello, name, sys.platform), flush=True)

    try:
        checks(board, 15000 if "C444" in hello else 60000, erase)
        board.send("D%d" % fail_count)
        time.sleep(0.2)
    except (OSError, serial.SerialException) as e:
        check("the port", False, e)
    board.close()

    print("ALL OK" if not fail_count else "%d FAILED" % fail_count)
    return fail_count


def checks(board, size, erase):
    # Left shown by a run cut short: the sketch couldn't write
    board.send("N")
    time.sleep(1.5)
    board.close()
    board.open()

    if erase and not check("the drive erased", board.ask("E", 120) == (1, 0)):
        return
    need = (3 * size + 25000) // 1024
    free = board.ask("F", 60)
    if not check("room on the drive", free is not None and free[0] >= need,
                 "no answer" if free is None else "%d KB free, %d needed" % (free[0], need)):
        if free:
            print("Remove files from the drive, or run again with --format, which erases ALL of it.")
        return

    number = random.randrange(1, 1 << 30)
    result = board.ask("S%d" % number, 120, show=True)
    if not check("the sketch's own checks", result is not None and result[0] == 0,
                 "no answer" if result is None else "%d failed" % result[0] if result[0] else ""):
        return

    # The PC has the drive
    check("begin()", board.ask("B") == (1, 0))
    drive = wait_until(lambda: find_drive(number), MOUNT_SECONDS)
    if not check("the PC mounts the drive", drive is not None, drive or "not in %ds" % MOUNT_SECONDS):
        return
    folder = os.path.join(drive, FOLDER)
    check("the PC reads the sketch's file", read(os.path.join(folder, "log.txt")) == b"twelve bytes\r\n" * 20)
    check("the sketch can't write meanwhile", board.ask("Wno.bin 100 1") == (0, 0))

    # Files from the PC, with EEPROM and SerialUSB busy
    files = {"pc%d.bin" % i: pattern(size, 10 + i) for i in range(3)}
    errors = []
    board.ask("G")
    start = time.perf_counter()
    writer = threading.Thread(target=write_files, args=(folder, files, errors))
    writer.start()
    asked = answered = 0
    while writer.is_alive():
        asked += 1
        answered += board.ask("P", 5) == (1, 0)
    rate = 3 * size / (time.perf_counter() - start) / 1024
    writes = board.ask("X")
    check("3 files from the PC", not errors, errors[0] if errors else "%.0f KB/s" % rate)
    check("SerialUSB meanwhile", asked and answered == asked, "%d of %d answered" % (answered, asked))
    check("EEPROM meanwhile", writes is not None and writes[0] > 0, "%d writes" % writes[0] if writes else "no answer")

    if not give_back(board, drive):
        return

    # The sketch has it again. The port may go away for a moment in end()
    board.send("N")
    time.sleep(1.5)
    board.close()
    board.open()
    for i, name in enumerate(files):
        same = board.ask("C%s %d" % (name, 10 + i))
        check("the sketch reads the PC's %s" % name, same == (size, 0), "%d of %d bytes" % (same[0], size) if same else "no answer")
    check("the sketch writes after end()", board.ask("Wafter.bin 5000 5") == (1, 0))
    check("the EEPROM's sum kept", board.ask("K") == (1, 0))

    # All of it is there after a reset
    board.send("Z")
    time.sleep(1)
    board.close()
    wait_until(lambda: set(ports()) - board.others, 20)
    board.open()
    check("after a reset, the sketch answers", board.hello().startswith("33_usb_drive "))
    check("after a reset, the EEPROM is the same", board.ask("V") == (1, 0))
    check("after a reset, begin()", board.ask("B") == (1, 0))
    drive = wait_until(lambda: find_drive(number), MOUNT_SECONDS)
    if not check("after a reset, the PC mounts the drive", drive is not None):
        return
    folder = os.path.join(drive, FOLDER)
    for name, data in files.items():
        check("after a reset, %s" % name, read(os.path.join(folder, name)) == data)
    check("after a reset, after.bin", read(os.path.join(folder, "after.bin")) == pattern(5000, 5))
    give_back(board, drive)


if __name__ == "__main__":
    sys.exit(main())
