#!/usr/bin/env python3
# Copyright (c) 2026 Tedd OKANO
# SPDX-License-Identifier: MIT
"""Runs upload_probe-rs.bat and upload.bat on Windows with a stand-in for
probe-rs and LinkServer (fake_tool), and checks what they were called with
and what the scripts say. No board is needed, and none is written.

    python test_upload_bat.py <fake_tool.exe>

It puts stand-ins in C:\\NXP, where upload.bat looks for LinkServer, so it
stops if there is one already.
"""

import json
import os
import shutil
import subprocess
import sys
import tempfile

TOOLS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "hardware", "nxp", "mcx", "tools")
TOOLS = os.path.normpath(TOOLS)
FAKE = os.path.abspath(sys.argv[1])
NXP = r"C:\NXP"
SERIAL = "PZU5XXMWG442Y3"
NO_PORT = "{upload.port.properties.serialNumber}"

failed = 0
root = tempfile.mkdtemp(prefix="mcx bat (test) ")  # spaces and parentheses on purpose
log = os.path.join(root, "calls.txt")


def install(folder, name):
    os.makedirs(folder, exist_ok=True)
    shutil.copy(FAKE, os.path.join(folder, name))
    return folder


def run(bat, args, **env):
    """(exit code, stdout, stderr, [arguments of each call], [exe of each call])"""
    if os.path.exists(log):
        os.remove(log)
    e = {k: v for k, v in os.environ.items() if not k.startswith(("FAKE_", "MCX_", "PROBE_RS"))}
    e.update(FAKE_LOG=log, FAKE_PROBES=f"[0]: MCU-Link -- 1fc9:0143:{SERIAL} (CMSIS-DAP)", **env)
    r = subprocess.run([os.path.join(TOOLS, bat), *args], env=e, capture_output=True, timeout=120)
    calls = []
    if os.path.exists(log):
        with open(log, encoding="utf-8") as f:
            calls = [json.loads(line) for line in f]
    return (r.returncode, r.stdout.decode("utf-8", "replace"), r.stderr.decode("utf-8", "replace"),
            [c["args"] for c in calls], [c["exe"] for c in calls])


def check(what, ok, result):
    global failed
    print(("ok    " if ok else "FAIL  ") + what)
    if not ok:
        failed += 1
        rc, out, err, calls, exes = result
        print(f"      exit {rc}\n      stdout {out!r}\n      stderr {err!r}\n      calls {calls}\n      exes {exes}")


def writes(calls, verb):
    return [c for c in calls if c and c[0] == verb]


def probe_rs():
    bundled = install(os.path.join(root, "tools", "probe-rs", "0.32.0"), "probe-rs.exe")
    plain_elf = r"C:\build\Blink.ino.elf"
    elfs = [plain_elf, r"C:\Users\Jane Doe\AppData\Local\arduino\sketches\AB12\Blink.ino.elf",
            r"C:\Users\Jane (work)\My Sketch\Blink.ino.elf"]

    def go(elf=plain_elf, serial=SERIAL, vid="0x1FC9", pid="0x0143", tool=bundled, verify="verify", **env):
        return run("upload_probe-rs.bat", [elf, "MCXA153", serial, vid, pid, tool, verify], **env)

    def expected(elf, probe=True, verify=True):
        return [["download", "--chip", "MCXA153"] + (["--probe", f"1fc9:0143:{SERIAL}"] if probe else [])
                + (["--verify"] if verify else []) + ["--reset", "--disable-progressbars", elf]]

    print("upload_probe-rs.bat")
    for elf in elfs:
        r = go(elf=elf)
        check(f"writes {elf}", r[0] == 0 and writes(r[3], "download") == expected(elf), r)
    r = go()
    check("says what probe-rs says on stdout, without its escape codes",
          "Finished in 1.23s" in r[1] and "\x1b" not in r[1] and r[2].strip() == "", r)
    r = go(verify="noverify")
    check("noverify leaves out --verify", writes(r[3], "download") == expected(plain_elf, verify=False), r)
    r = go(FAKE_LIST_MISSES="1")
    check("finds a probe the first listing left out",
          len(writes(r[3], "list")) == 2 and writes(r[3], "download") == expected(plain_elf), r)
    r = go(serial="NOSUCHPROBE")
    check("looks three times for a probe that isn't there, then goes on without --probe",
          r[0] == 0 and len(writes(r[3], "list")) == 3 and "is not among probe-rs's probes" in r[1]
          and writes(r[3], "download") == expected(plain_elf, probe=False), r)
    for serial, name in (("", "an empty serial number"), (NO_PORT, "no port selected")):
        r = go(serial=serial, vid="{upload.port.properties.vid}", pid="{upload.port.properties.pid}")
        check(f"{name}: without --probe",
              r[0] == 0 and "The port gave no serial number" in r[1]
              and writes(r[3], "download") == expected(plain_elf, probe=False), r)
    r = go(vid="0x2341")
    check("a port that isn't a probe: without --probe",
          r[0] == 0 and not writes(r[3], "list") and writes(r[3], "download") == expected(plain_elf, probe=False), r)
    r = go(FAKE_FAILS="1")
    check("tries again, and leaves out what the failed try said",
          r[0] == 0 and "Written on try 2 of 3" in r[1] and "made to fail" not in r[1] + r[2], r)
    r = go(FAKE_FAILS="2")
    check("tries a third time", r[0] == 0 and "Written on try 3 of 3" in r[1], r)
    r = go(FAKE_FAILS="9")
    check("fails after three, and shows all three",
          r[0] == 1 and len(writes(r[3], "download")) == 3 and "could not write the board in 3 tries" in r[2]
          and all(f"made to fail, call {n}" in r[1] for n in (1, 2, 3)) and "\x1b" not in r[1]
          and "If more than one board" not in r[1], r)
    r = go(FAKE_FAILS="9", serial="")
    check("without --probe, a failure says to select the port", r[0] == 1 and "If more than one board" in r[1], r)

    own = install(os.path.join(root, "own"), "probe-rs.exe")
    r = go(MCX_PROBE_RS=os.path.join(own, "probe-rs.exe"))
    check("MCX_PROBE_RS comes first", r[0] == 0 and all(own in e for e in r[4]) and len(r[4]) > 0, r)
    missing = "{runtime.tools.probe-rs.path}"
    r = go(tool=missing, PATH=os.environ["PATH"] + ";" + own)
    check("without the package's, the one on PATH", r[0] == 0 and len(r[3]) > 0, r)
    r = go(tool=missing)
    check("none at all: says so", r[0] == 1 and "probe-rs not found" in r[1] and not r[3], r)


def linkserver():
    target = "MCXA153:FRDM-MCXA153"
    plain_elf = r"C:\build\Blink.ino.elf"

    def go(elf=plain_elf, serial=SERIAL, vid="0x1FC9", **env):
        return run("upload.bat", [elf, target, serial, vid], **env)

    def expected(elf, probe=True):
        return [["flash"] + (["--probe", SERIAL] if probe else []) + [target, "load", elf]]

    print("upload.bat")
    r = go()
    check("no LinkServer: says so", r[0] == 1 and "LinkServer not found" in r[1], r)
    install(NXP + r"\LinkServer_26.9.130", "LinkServer.exe")
    r = go()
    check("only 26.9: uses it", r[0] == 0 and all("26.9.130" in e for e in r[4]) and len(r[4]) > 0, r)
    r = go(FAKE_FAILS="9")
    check("only 26.9, and it fails: explains", r[0] == 1 and "reads the FRDM-MCXA153's flash as 32KB" in r[1], r)
    for v in ("25.12.83", "26.6.137", "26.12.162"):
        install(NXP + "\\LinkServer_" + v, "LinkServer.exe")
    r = go()
    check("picks the newest version, by number",
          r[0] == 0 and all("26.12.162" in e for e in r[4]) and writes(r[3], "flash") == expected(plain_elf), r)
    for elf in (r"C:\Users\Jane Doe\AppData\Local\arduino\sketches\AB12\Blink.ino.elf",
                r"C:\Users\Jane (work)\My Sketch\Blink.ino.elf"):
        r = go(elf=elf)
        check(f"writes {elf}", r[0] == 0 and writes(r[3], "flash") == expected(elf), r)
    r = go(serial="NOSUCHPROBE")
    check("a probe that isn't listed: without --probe",
          r[0] == 0 and writes(r[3], "flash") == expected(plain_elf, probe=False), r)
    r = go(serial=NO_PORT, vid="{upload.port.properties.vid}")
    check("no port selected: without --probe",
          r[0] == 0 and writes(r[3], "flash") == expected(plain_elf, probe=False), r)


if os.path.exists(NXP):
    sys.exit(f"{NXP} exists: this test puts stand-ins there, so it doesn't run where LinkServer is installed")
try:
    probe_rs()
    linkserver()
finally:
    shutil.rmtree(root, ignore_errors=True)
    shutil.rmtree(NXP, ignore_errors=True)
print(f"{failed} failed" if failed else "ALL OK")
sys.exit(1 if failed else 0)
