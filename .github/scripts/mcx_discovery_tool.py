#!/usr/bin/env python3
"""Package mcx-discovery as a Boards Manager tool, and check its index entry.

mcx-discovery (tools/mcx-discovery/) is a tool of its own in the package
index, not a file inside the platform: the IDE keeps a discovery running,
and Windows refuses to delete a running .exe, so upgrading a platform that
carried its own copy failed with "Access is denied" (0.12.0 to 1.0.0).
arduino-cli leaves an old tool version behind when it cannot remove it,
without failing the upgrade.

A tool version's archives are attached to the GitHub release of the same
name: version 1.0.1 is at .../releases/download/1.0.1/. A version keeps
being used by later platform releases until the binaries change; then the
binaries get a new version (the platform release that first carries them).
The archives are uncompressed zips built in a fixed way, so the same
binaries always give the same checksum on any machine, and the index entry
can be checked against the committed binaries on every push.

  archives OUTDIR   write the archives to upload to the release
  index VERSION     add or rewrite tools[]'s mcx-discovery VERSION entry
  check             the newest entry matches the committed binaries
  install           copy this machine's binary into Arduino15 for the
                    development symlink (macOS and Linux)
"""

import argparse
import hashlib
import io
import json
import os
import platform
import shutil
import sys
import zipfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BIN_DIR = os.path.join(REPO, "tools/mcx-discovery")
PACKAGE_INDEX = os.path.join(REPO, "package_nxp_mcx_index.json")
RELEASES = "https://github.com/teddokano/mcx-arduino-core/releases/download"
NAME = "mcx-discovery"

# Boards Manager host -> committed binary. i686-mingw32 is what the probe-rs
# entry uses for the same 64-bit Windows build (checked on Windows from 0.13.0).
HOSTS = [
    ("arm64-apple-darwin", "darwin-arm64"),
    ("x86_64-apple-darwin", "darwin-amd64"),
    ("x86_64-linux-gnu", "linux-amd64"),
    ("aarch64-linux-gnu", "linux-arm64"),
    ("i686-mingw32", "windows-amd64"),
]

# Fixed, so an archive depends on the binary alone (zip dates start at 1980).
DATE = (2020, 1, 1, 0, 0, 0)


def binary_path(target):
    return os.path.join(BIN_DIR, "%s-%s%s" % (NAME, target, ".exe" if target.startswith("windows") else ""))


def archive_name(version, target):
    return "%s-%s-%s.zip" % (NAME, version, target)


def archive_bytes(target):
    """One folder, mcx-discovery/, holding mcx-discovery (.exe on Windows) and LICENSE.

    LICENSE (this project's MIT license and Go's, whose standard library is
    in the executable) is a file of its own, not THIRD_PARTY_NOTICES.md, so
    that editing the notices does not change a released archive.

    arduino-cli strips the single top folder and runs <tool>/mcx-discovery,
    which is what pluggable_discovery.required names.

    The Windows archive also holds post_install.bat, which Boards Manager
    runs right after installing the tool and before removing the core
    being updated: it stops and deletes the mcx-discovery-windows-amd64.exe
    that cores 0.12.0-1.0.0 run from their own folder, so that removing
    them no longer fails with "Access is denied" (issue #7).
    """
    exe = ".exe" if target.startswith("windows") else ""
    with open(binary_path(target), "rb") as f:
        data = f.read()
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_STORED) as z:
        folder = zipfile.ZipInfo(NAME + "/", DATE)
        folder.create_system = 3
        folder.external_attr = (0o40755 << 16) | 0x10
        z.writestr(folder, b"")
        info = zipfile.ZipInfo("%s/%s%s" % (NAME, NAME, exe), DATE)
        info.create_system = 3
        info.external_attr = 0o100755 << 16
        info.compress_type = zipfile.ZIP_STORED
        z.writestr(info, data)
        with open(os.path.join(BIN_DIR, "LICENSE"), "rb") as f:
            notice = zipfile.ZipInfo(NAME + "/LICENSE", DATE)
            notice.create_system = 3
            notice.external_attr = 0o100644 << 16
            z.writestr(notice, f.read())
        if exe:
            with open(os.path.join(BIN_DIR, "post_install.bat"), "rb") as f:
                script = zipfile.ZipInfo(NAME + "/post_install.bat", DATE)
                script.create_system = 3
                script.external_attr = 0o100644 << 16
                z.writestr(script, f.read())
    return buf.getvalue()


def systems(version):
    out = []
    for host, target in HOSTS:
        data = archive_bytes(target)
        name = archive_name(version, target)
        out.append({
            "host": host,
            "url": "%s/%s/%s" % (RELEASES, version, name),
            "archiveFileName": name,
            "checksum": "SHA-256:" + hashlib.sha256(data).hexdigest(),
            "size": str(len(data)),
        })
    return out


def version_key(v):
    return tuple(int(x) for x in v.split("."))


def load_index():
    with open(PACKAGE_INDEX) as f:
        return json.load(f)


def entries(index):
    return [t for t in index["packages"][0]["tools"] if t["name"] == NAME]


def newest(index):
    found = entries(index)
    return max(found, key=lambda t: version_key(t["version"])) if found else None


def check():
    """Return a list of problems; empty if the newest entry matches the binaries."""
    entry = newest(load_index())
    if entry is None:
        return ["package_nxp_mcx_index.json's tools[] has no %s entry -- run "
                "`%s index <version>`" % (NAME, os.path.relpath(__file__, REPO))]
    want = systems(entry["version"])
    if entry["systems"] != want:
        return ["tools[]'s %s %s does not match tools/mcx-discovery/'s binaries, LICENSE and post_install.bat. If they "
                "changed, give them a new version (the platform release that will "
                "carry them) with `%s index <version>`; a released version's archives must "
                "not change" % (NAME, entry["version"], os.path.relpath(__file__, REPO))]
    return []


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("archives")
    p.add_argument("outdir")
    p.add_argument("--version", help="default: the newest index entry")
    p = sub.add_parser("index")
    p.add_argument("version")
    sub.add_parser("check")
    p = sub.add_parser("install")
    p.add_argument("--arduino15", default=os.path.expanduser(
        "~/Library/Arduino15" if sys.platform == "darwin" else "~/.arduino15"))
    args = parser.parse_args()

    if args.cmd == "archives":
        version = args.version or newest(load_index())["version"]
        os.makedirs(args.outdir, exist_ok=True)
        for _, target in HOSTS:
            path = os.path.join(args.outdir, archive_name(version, target))
            with open(path, "wb") as f:
                f.write(archive_bytes(target))
            print(path)
        return 0

    if args.cmd == "index":
        index = load_index()
        tools = index["packages"][0]["tools"]
        entry = {"name": NAME, "version": args.version, "systems": systems(args.version)}
        for i, t in enumerate(tools):
            if t["name"] == NAME and t["version"] == args.version:
                tools[i] = entry
                break
        else:
            tools.append(entry)
        with open(PACKAGE_INDEX, "w") as f:
            json.dump(index, f, indent=2)
        print("%s %s: %d systems written to package_nxp_mcx_index.json" % (NAME, args.version, len(HOSTS)))
        return 0

    if args.cmd == "check":
        problems = check()
        for problem in problems:
            print("FAIL %s" % problem)
        if not problems:
            print("ok: %s %s matches the committed binaries" % (NAME, newest(load_index())["version"]))
        return 1 if problems else 0

    if args.cmd == "install":
        machine = platform.machine().lower()
        arch = "arm64" if machine in ("arm64", "aarch64") else "amd64"
        osname = {"darwin": "darwin", "linux": "linux"}.get(sys.platform)
        if osname is None:
            print("install: only macOS and Linux")
            return 1
        version = newest(load_index())["version"]
        dest = os.path.join(args.arduino15, "packages/nxp/tools", NAME, version)
        os.makedirs(dest, exist_ok=True)
        shutil.copy2(binary_path("%s-%s" % (osname, arch)), os.path.join(dest, NAME))
        print(os.path.join(dest, NAME))
        return 0


if __name__ == "__main__":
    sys.exit(main())
