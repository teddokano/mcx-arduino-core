#!/usr/bin/env python3
"""Build a sketch with a known mcx core, flash it, and judge its serial log.

  hw.py boards
  hw.py run <sketch folder> [board ...] [--core REPO] [--timeout 60]
        [--build-only] [--no-verdict] [--options upload_method=linkserver]
        [--port board=/dev/cu.usbmodemXXXX] [--work DIR]

Boards are a153 n947 a156 n236 c444; with none given, every connected one
(with --build-only, all five).

The core is taken from the repository the sketch is in, or from --core. It is
linked in under a vendor name of its own (mcxverify), so neither a release from
Boards Manager nor the IDE's development link can be built by mistake.

Exit status: 0 only if every board built and, unless --build-only, gave its
verdict "ALL OK" (with --no-verdict: was flashed and printed something).
Standard library only.
"""
import argparse, json, os, re, subprocess, sys, tempfile, termios, threading, time
from concurrent.futures import ThreadPoolExecutor

CLI = os.environ.get("ARDUINO_CLI", "arduino-cli")
BOARDS = ["a153", "n947", "a156", "n236", "c444"]
VENDOR = "mcxverify"
VERDICT = re.compile(r"\bALL OK\b|\b\d+ FAILED\b")
upload_lock = threading.Lock()


def connected():
    """{board: [port, ...]} from the MCU-Links the discovery names."""
    r = subprocess.run([CLI, "board", "list", "--json"], capture_output=True, text=True)
    if r.returncode:
        sys.exit("board list failed: " + r.stderr[-500:])
    found = {}
    for p in json.loads(r.stdout).get("detected_ports") or []:
        address = p["port"]["address"]
        names = {m.get("fqbn", "").rsplit("frdm_mcx", 1)[-1]
                 for m in p.get("matching_boards") or [] if "frdm_mcx" in m.get("fqbn", "")}
        if len(names) == 1:
            found.setdefault(names.pop(), []).append(address)
        elif names or "usbmodem" in address or "ttyACM" in address:
            found.setdefault("unknown", []).append(address)
    # the builtin serial discovery reports the same ports, without a board
    named = {p for b, ps in found.items() if b != "unknown" for p in ps}
    found["unknown"] = sorted(set(found.get("unknown", [])) - named)
    return {b: ps for b, ps in found.items() if ps}


def repo_of(path):
    r = subprocess.run(["git", "-C", path, "rev-parse", "--show-toplevel"], capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else ""


def make_user_dir(work, core):
    """A sketchbook with this core in it, and the user's own libraries."""
    user = os.path.join(work, "user")
    os.makedirs(os.path.join(user, "hardware", VENDOR), exist_ok=True)
    links = {os.path.join(user, "hardware", VENDOR, "mcx"): core}
    libs = os.path.expanduser("~/Documents/Arduino/libraries")
    if os.path.isdir(libs):
        links[os.path.join(user, "libraries")] = libs
    for link, target in links.items():
        if os.path.islink(link):
            os.unlink(link)
        os.symlink(target, link)
    return user


def build(board, a):
    out = os.path.join(a.work, "out." + board, a.name)
    env = dict(os.environ, ARDUINO_DIRECTORIES_USER=a.user,
               ARDUINO_BUILD_CACHE_PATH=os.path.join(a.work, "cache." + board))
    fqbn = f"{VENDOR}:mcx:frdm_mcx{board}" + (":" + a.options if a.options else "")
    r = subprocess.run([CLI, "compile", "-v", "--warnings", "all", "-b", fqbn, "--output-dir", out, a.sketch],
                       capture_output=True, text=True, env=env, stdin=subprocess.DEVNULL)
    text = r.stdout + r.stderr
    log = os.path.join(a.work, f"{a.name}.{board}.build.log")
    open(log, "w").write(text)
    if r.returncode:
        first = next((l for l in text.splitlines() if "error:" in l), text.strip()[-300:])
        return False, f"BUILD FAILED (exit {r.returncode}): {first}  [{log}]"
    # the messages are translated, the paths are not
    if f"/hardware/{VENDOR}/mcx/cores/" not in text or "/packages/nxp/hardware/" in text:
        return False, f"WRONG CORE: not only {a.core} was used  [{log}]"
    return True, f"built, {len(re.findall(r'warning:', text))} warnings"


def open_port(port, baud):
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    t = termios.tcgetattr(fd)
    speed = getattr(termios, f"B{baud}")
    t[0] = t[1] = t[3] = 0
    t[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    t[4] = t[5] = speed
    termios.tcsetattr(fd, termios.TCSANOW, t)
    termios.tcflush(fd, termios.TCIFLUSH)
    return fd


def read_some(fd):
    try:
        return os.read(fd, 4096)
    except BlockingIOError:
        return b""


def run(board, port, a):
    """Listen first, then flash: a sketch that prints once is missed otherwise."""
    env = dict(os.environ, ARDUINO_DIRECTORIES_USER=a.user)
    fqbn = f"{VENDOR}:mcx:frdm_mcx{board}" + (":" + a.options if a.options else "")
    cmd = [CLI, "upload", "-b", fqbn, "-p", port, "--input-dir", os.path.join(a.work, "out." + board, a.name)]
    log = os.path.join(a.work, f"{a.name}.{board}.serial.log")
    try:
        fd = open_port(port, a.baud)
    except OSError as e:
        return False, f"CANNOT OPEN {port}: {e} (a Serial Monitor on it?)"
    data, stop = bytearray(), threading.Event()
    lost = []

    def reader():
        while not stop.is_set():
            try:
                chunk = read_some(fd)
            except OSError as e:
                lost.append(str(e))
                return
            data.extend(chunk) if chunk else time.sleep(0.02)

    try:
        with upload_lock:
            time.sleep(0.2)
            while read_some(fd):  # what the sketch before this one was saying
                pass
            th = threading.Thread(target=reader, daemon=True)
            th.start()
            u = subprocess.run(cmd, capture_output=True, text=True, env=env, stdin=subprocess.DEVNULL, timeout=180)
        if u.returncode:
            ulog = os.path.join(a.work, f"{a.name}.{board}.upload.log")
            open(ulog, "w").write(u.stdout + u.stderr)
            return False, f"UPLOAD FAILED (exit {u.returncode}): {(u.stdout + u.stderr).strip()[-300:]}  [{ulog}]"
        end = time.time() + a.timeout
        while time.time() < end and not lost:
            text = data.decode(errors="replace")
            if faults(own(text, a.banner)) or (not a.no_verdict and judge(text, a.banner)[0] is not None):
                time.sleep(1.0)  # the lines after the verdict
                break
            time.sleep(0.1)
    except subprocess.TimeoutExpired:
        return False, "UPLOAD HUNG for 180 s"
    finally:
        stop.set()
        time.sleep(0.1)
        os.close(fd)
        open(log, "wb").write(data)
    text = data.decode(errors="replace")
    mine = own(text, a.banner)
    if faults(mine):
        return False, f"STOPPED: {faults(mine)[0]}  [{log}]"
    if lost:
        return False, f"PORT LOST: {lost[0]}  [{log}]"
    if a.no_verdict:
        return bool(data), (f"{len(data)} bytes printed; read them" if data else "PRINTED NOTHING") + f"  [{log}]"
    ok, why = judge(text, a.banner)
    if ok is None:
        if faults(text):
            why += f"; before it, from this sketch or the last one: {faults(text)[-1]}"
        return False, f"NO VERDICT in {a.timeout} s: {why}  [{log}]"
    fails = [l.strip() for l in mine.splitlines() if re.search(r"\bFAIL\b", l)]
    return ok, why + ("".join("\n        " + l for l in fails[:12]) if not ok else "") + f"  [{log}]"


def own(text, banner):
    """What came from this sketch: the last one may still be talking (a
    stopped sketch repeats its error) until the upload erases it."""
    return text[text.find(banner):] if banner in text else ""


def faults(text):
    return [l.strip() for l in text.splitlines() if l.startswith("error: ")]


def judge(text, banner):
    """(True/False/None, why). Only what follows the sketch's own title counts."""
    if banner:
        at = text.rfind(banner)
        if at < 0:
            return None, "the sketch's title line never came" + ("" if text else ", nor anything else")
        text = text[at:]
    found = VERDICT.findall(text)
    if not found:
        last = [l for l in text.splitlines() if l.strip()]
        return None, "last line: " + (last[-1].strip()[:120] if last else "(nothing printed)")
    return found[-1] == "ALL OK", found[-1]


def main():
    if sys.argv[1:2] == ["boards"]:
        found = connected()
        for b in BOARDS + ["unknown"]:
            for p in found.get(b, []):
                print(f"{b:8}{p}" + ("   (name it with --port BOARD=...)" if b == "unknown" else ""))
        if not found:
            print("no boards")
        return 0
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["run"])
    ap.add_argument("sketch")
    ap.add_argument("boards", nargs="*")
    ap.add_argument("--core", default="")
    ap.add_argument("--timeout", type=float, default=60)
    ap.add_argument("--build-only", action="store_true")
    ap.add_argument("--no-verdict", action="store_true")
    ap.add_argument("--options", default="")
    ap.add_argument("--port", action="append", default=[], metavar="BOARD=PORT")
    ap.add_argument("--work", default="")
    a = ap.parse_args()

    a.sketch = os.path.realpath(a.sketch)
    a.name = os.path.basename(a.sketch)
    ino = os.path.join(a.sketch, a.name + ".ino")
    if not os.path.isfile(ino):
        sys.exit(f"no {ino}")
    repo = os.path.realpath(os.path.expanduser(a.core)) if a.core else repo_of(a.sketch)
    a.core = os.path.join(repo, "hardware/nxp/mcx")
    if not repo or not os.path.isfile(os.path.join(a.core, "platform.txt")):
        sys.exit("no core next to the sketch; name the repository with --core")
    bad = [b for b in a.boards if b not in BOARDS]
    if bad:
        sys.exit(f"unknown board {bad}; use {BOARDS}")
    source = open(ino, encoding="utf-8", errors="replace").read()
    m = re.search(r"Serial\.begin\((\d+)", source)
    a.baud = int(m.group(1)) if m else 115200
    titles = re.findall(r'"(?:\\n)?(=== [^"\\]{6,}?)(?: *===)?(?:\\n)?"', source)
    a.banner = titles[0].strip() if titles else ""

    ports = {}
    if not a.build_only:
        given = dict(p.split("=", 1) for p in a.port)
        found = {} if a.boards and set(a.boards) <= set(given) else connected()
        for b in a.boards or [b for b in BOARDS if b in found or b in given]:
            p = [given[b]] if b in given else found.get(b, [])
            if len(p) != 1:
                sys.exit(f"{b}: {len(p)} connected {p}; connect one, or name it with --port {b}=...")
            ports[b] = p[0]
        if not ports:
            sys.exit(f"no boards connected (seen: {found or 'nothing'})")
    boards = a.boards or list(ports) or BOARDS

    a.work = a.work or tempfile.mkdtemp(prefix="mcx-verify.", suffix=".noindex")
    os.makedirs(a.work, exist_ok=True)
    a.user = make_user_dir(a.work, a.core)
    rev = subprocess.run(["git", "-C", repo, "describe", "--always", "--dirty", "--all", "--long"],
                         capture_output=True, text=True).stdout.strip()
    print(f"sketch {a.name}\ncore   {a.core} ({rev})\nlogs   {a.work}")
    if not a.build_only and not a.no_verdict and not a.banner:
        print("note   no title line in the sketch: a verdict left over from the last one can't be told apart")

    def one(b):
        ok, why = build(b, a)
        if ok and not a.build_only:
            built = why
            ok, why = run(b, ports[b], a)
            why = f"{why} ({built}, {ports[b]})"
        print(f"{'OK  ' if ok else 'FAIL'}  {b}  {why}", flush=True)
        return ok

    with ThreadPoolExecutor(len(boards)) as ex:
        results = list(ex.map(one, boards))
    print(f"{sum(results)} of {len(results)} boards OK")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
