#!/usr/bin/env python3
# Copyright (c) 2026 Tedd OKANO
# SPDX-License-Identifier: MIT
"""Rehearses a release's package before there is a release: installs the zip
that would be released the way Boards Manager does, and updates to it from
older releases. The regression check builds from the repository's own files,
so it can't see a fault that is only in the zip.

    release_rehearsal.py make <dir> [<commit>]   # the zip and an index for it
    release_rehearsal.py run <dir> [<older version> ...]

make takes the version from the commit's platform.txt (the commit is HEAD
unless given) and copies the newest index entry for it, as the release does.
Archives this repository doesn't have yet (a new version of mcx-discovery)
are not made: the index has to have the tools the platform asks for.

run serves <dir> on this computer only, and in a folder of its own, away
from the Arduino IDE's: installs the new version, compares what was installed
with the zip, asks for the ports, builds sketches for every board; then for
each older version (the one before, if none is given), installs that from the
published index and updates it, with its mcx-discovery kept running, as
Arduino IDE keeps it. Needs arduino-cli and the network. No board is needed.
"""

import functools
import hashlib
import http.server
import json
import os
import shutil
import subprocess
import sys
import tempfile
import threading
import zipfile

INDEX = "package_nxp_mcx_index.json"
PUBLISHED = "https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/" + INDEX
REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
BOARDS = ["frdm_mcxa153", "frdm_mcxn947", "frdm_mcxa156", "frdm_mcxn236", "frdm_mcxc444"]
SKETCHES = ["examples/release_check/01_no_wiring_checks", "examples/release_check/04_mcxpinstate_audit",
            "examples/release_check/17_software_serial", "examples/release_check/33_usb_drive",
            "examples/Arduino_compatible_API/test_OneWire"]
PORT = 18471

failed = 0


def check(what, ok, detail=""):
    global failed
    print(("ok    " if ok else "FAIL  ") + what, flush=True)
    if not ok:
        failed += 1
        print("      " + str(detail).strip().replace("\n", "\n      ")[-3000:], flush=True)
    return ok


def git(*args):
    return subprocess.run(["git", "-C", REPO, *args], check=True, capture_output=True).stdout


def number(version):
    return tuple(int(n) for n in version.split("."))


def make(folder, commit="HEAD"):
    os.makedirs(folder, exist_ok=True)
    platform = git("show", commit + ":hardware/nxp/mcx/platform.txt").decode()
    version = next(line[8:].strip() for line in platform.splitlines() if line.startswith("version="))
    name = "mcx-arduino-core-%s.zip" % version
    data = git("archive", "--format=zip", "--prefix=mcx/", commit + ":hardware/nxp/mcx")
    with open(os.path.join(folder, name), "wb") as f:
        f.write(data)

    index = json.loads(git("show", commit + ":" + INDEX))
    platforms = index["packages"][0]["platforms"]
    platforms[:] = [p for p in platforms if p["version"] != version]
    entry = json.loads(json.dumps(max(platforms, key=lambda p: number(p["version"]))))
    entry.update(version=version, url="http://127.0.0.1:%d/%s" % (PORT, name), archiveFileName=name,
                 checksum="SHA-256:" + hashlib.sha256(data).hexdigest(), size=str(len(data)))
    platforms.append(entry)
    with open(os.path.join(folder, INDEX), "w", encoding="utf-8") as f:
        json.dump(index, f, indent=2)
    print("%s, %d bytes" % (name, len(data)))


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


class Setup:
    """An arduino-cli with folders of its own"""

    def __init__(self, root, name):
        self.data = os.path.join(root, name)
        self.packages = os.path.join(self.data, "packages", "nxp")
        self.env = dict(os.environ, ARDUINO_DIRECTORIES_DATA=self.data,
                        ARDUINO_DIRECTORIES_USER=os.path.join(root, "user"),
                        ARDUINO_DIRECTORIES_DOWNLOADS=os.path.join(root, "downloads"),
                        ARDUINO_BUILD_CACHE_PATH=os.path.join(root, "cache"))

    def cli(self, url, *args):
        r = subprocess.run(["arduino-cli", "--no-color", "--additional-urls", url, *args], env=self.env,
                           stdin=subprocess.DEVNULL, capture_output=True, timeout=900)
        return r.returncode == 0, (r.stdout + r.stderr).decode("utf-8", "replace")

    def fetch(self, url, *args):
        for _ in range(3):  # downloads fail now and then
            ok, out = self.cli(url, *args)
            if ok:
                break
        return ok, out

    def builds(self, url, board, sketch, version):
        """Whether it builds, with this version's core"""
        ok, out = self.cli(url, "compile", "--json", "--fqbn", "nxp:mcx:" + board, os.path.join(REPO, sketch))
        try:
            result = json.loads(out)
            used = result["builder_result"]["build_platform"]["install_dir"]
        except (ValueError, KeyError, TypeError):
            return False, out
        ok = ok and os.path.realpath(used) == os.path.realpath(self.core(version))
        return ok, "with %s\n%s" % (used, result.get("compiler_err"))

    def installed(self):
        try:
            return sorted(os.listdir(os.path.join(self.packages, "hardware", "mcx")))
        except OSError:
            return []

    def core(self, version):
        return os.path.join(self.packages, "hardware", "mcx", version)


def same_as_zip(core, path):
    """What differs between an installed core and the zip"""
    wrong, names = [], set()
    with zipfile.ZipFile(path) as z:
        for info in z.infolist():
            name = info.filename.split("/", 1)[1]
            if info.is_dir():
                continue
            names.add(os.path.normpath(name))
            file = os.path.join(core, *name.split("/"))
            if not os.path.isfile(file):
                wrong.append("missing: " + name)
                continue
            with open(file, "rb") as f:
                if f.read() != z.read(info):
                    wrong.append("different: " + name)
            if os.name != "nt" and (info.external_attr >> 16) & 0o111 and not os.access(file, os.X_OK):
                wrong.append("not executable: " + name)
    for folder, _, files in os.walk(core):
        for name in files:
            name = os.path.relpath(os.path.join(folder, name), core)
            if name not in names and name != "installed.json":
                wrong.append("extra: " + name)
    return wrong


def discovery_of(setup, version):
    """The program Arduino IDE keeps running for this version, if any"""
    for top in (os.path.join(setup.core(version), "tools", "mcx-discovery"),
                os.path.join(setup.packages, "tools", "mcx-discovery")):
        for folder, _, files in os.walk(top):
            for name in sorted(files):
                path = os.path.join(folder, name)
                if name.startswith("mcx-discovery") and "src" not in folder and (
                        name.endswith(".exe") if os.name == "nt" else os.access(path, os.X_OK)):
                    try:
                        p = subprocess.Popen([path], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
                        p.stdin.write(b'HELLO 1 "rehearsal"\n')
                        p.stdin.flush()
                        if b"hello" in p.stdout.readline():
                            return p
                        p.kill()
                    except OSError:  # another system's
                        pass
    return None


def run(folder, older):
    with open(os.path.join(folder, INDEX), encoding="utf-8") as f:
        platforms = json.load(f)["packages"][0]["platforms"]
    versions = sorted((p["version"] for p in platforms), key=number)
    new = versions[-1]
    archive = os.path.join(folder, "mcx-arduino-core-%s.zip" % new)
    local = "http://127.0.0.1:%d/%s" % (PORT, INDEX)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), functools.partial(Quiet, directory=folder))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    # Short, with a space: on Windows gcc finds no file whose path is over 260
    # characters, and the toolchain's own take some 190 of them
    root = tempfile.mkdtemp(prefix="mcx ")
    try:
        print("== %s, installed new" % new)
        s = Setup(root, "new")
        s.fetch(local, "core", "update-index")
        ok, out = s.fetch(local, "core", "install", "--run-post-install", "nxp:mcx@" + new)
        if check("installs", ok and s.installed() == [new], out):
            wrong = same_as_zip(s.core(new), archive)
            check("the installed files are the zip's", not wrong, "\n".join(wrong[:20]))
            ok, out = s.cli(local, "board", "list")
            check("lists the ports", ok and "rror" not in out, out)
            for board in BOARDS:
                for sketch in SKETCHES:
                    ok, out = s.builds(local, board, sketch, new)
                    check("builds %s for %s" % (os.path.basename(sketch), board), ok, out)
            ok, out = s.cli(local, "core", "uninstall", "nxp:mcx")
            check("uninstalls", ok and not s.installed(), out)

        for old in older or versions[-2:-1]:
            print("== from %s to %s" % (old, new))
            s = Setup(root, old)
            s.fetch(PUBLISHED, "core", "update-index")
            ok, out = s.fetch(PUBLISHED, "core", "install", "--run-post-install", "nxp:mcx@" + old)
            if not check("installs %s" % old, ok and s.installed() == [old], out):
                continue
            discovery = discovery_of(s, old)
            check("its mcx-discovery runs", discovery is not None)
            s.fetch(local, "core", "update-index")
            ok, out = s.fetch(local, "core", "upgrade", "--run-post-install", "nxp:mcx")
            check("updates, and leaves no %s behind" % old, ok and s.installed() == [new], "%s\n%s" % (s.installed(), out))
            if discovery:
                discovery.kill()
                discovery.wait()
            wrong = same_as_zip(s.core(new), archive)
            check("the installed files are the zip's", not wrong, "\n".join(wrong[:20]))
            ok, out = s.builds(local, BOARDS[0], SKETCHES[0], new)
            check("builds a sketch", ok, out)
    finally:
        server.shutdown()
        shutil.rmtree(root, ignore_errors=True)
    print("%d FAILED" % failed if failed else "ALL OK")
    return 1 if failed else 0


if len(sys.argv) >= 3 and sys.argv[1] == "make":
    make(os.path.abspath(sys.argv[2]), *sys.argv[3:4])
elif len(sys.argv) >= 3 and sys.argv[1] == "run":
    sys.exit(run(os.path.abspath(sys.argv[2]), sys.argv[3:]))
else:
    sys.exit(__doc__)
