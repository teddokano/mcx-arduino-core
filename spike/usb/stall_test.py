"""Runs usb_stall.ino's checks: python3 stall_test.py <J8 port> <MCU-Link port>"""
import os, re, select, sys, termios, threading, time, tty

def open_port(path, speed=None):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    tty.setraw(fd)
    if speed:
        a = termios.tcgetattr(fd); a[4] = a[5] = speed
        termios.tcsetattr(fd, termios.TCSANOW, a)
    return fd

usb, link = sys.argv[1:3]
log = open_port(link, termios.B115200)
text = ""

def wait_for(pattern, seconds):
    global text
    end = time.time() + seconds
    while time.time() < end:
        m = re.search(pattern, text)
        if m:
            text = text[m.end():]
            return [int(g) for g in m.groups() if g]
        if select.select([log], [], [], 0.1)[0]:
            text += os.read(log, 4096).decode(errors="replace")
    return None

failed = 0
def check(name, ok, detail):
    global failed
    failed += not ok
    print("PASS" if ok else "FAIL", name, detail)

r = wait_for(r"closed sent (\d+) ms (\d+)\r", 5)
check("closed port: nothing taken, no wait", r is not None and r[0] == 0 and r[1] <= 1, r)

fd = open_port(usb); time.sleep(0.3); text = ""
os.write(fd, b"w")
r = wait_for(r"unread sent (\d+) ms (\d+)\r", 25)
check("open but unread: gives up", r is not None and r[0] < 8192 * 1024 and r[1] >= 100, r)
os.close(fd); time.sleep(0.5)

fd = open_port(usb); time.sleep(0.3); termios.tcflush(fd, termios.TCIFLUSH)
data = bytes((i * 7) & 255 for i in range(20000))
os.write(fd, b"r"); sent = 0; end = time.time() + 8
while sent < len(data) and time.time() < end:
    if select.select([], [fd], [], 0.1)[1]:
        try: sent += os.write(fd, data[sent:sent + 1024])
        except BlockingIOError: time.sleep(0.005)
r = wait_for(r"late got (\d+) wrong (\d+)\r", 10)
check("read late: nothing lost", r == [20000, 0], r)

termios.tcflush(fd, termios.TCIFLUSH); os.write(fd, b"f"); got = b""; end = time.time() + 2
while time.time() < end and b"tail" not in got:
    if select.select([fd], [], [], 0.1)[0]:
        try: got += os.read(fd, 4096)
        except OSError: break
check("flush() then end(): the tail arrives", b"tail" in got, got[-20:])
os.close(fd)
check("begin() after end()", wait_for(r"back()", 5) is not None or "back" in text, "")
end = time.time() + 8; ok = False
while time.time() < end and not ok:
    time.sleep(0.3)
    try: fd = open_port(usb); ok = True; os.close(fd)
    except OSError: pass
check("the port comes back", ok, "")
sys.exit(failed)
