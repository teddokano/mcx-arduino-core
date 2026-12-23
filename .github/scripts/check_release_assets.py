#!/usr/bin/env python3
"""Download the tool archives this release's index entry needs from this repository, and check them.

From 1.0.1 the release has to carry archives of its own: mcx-discovery's
five (.github/scripts/mcx_discovery_tool.py) and, when probe-rs's version
changes, probe-rs's Windows zip (.github/scripts/probe_rs_tool.py). If one
is missing or not the file the index describes, Boards Manager cannot
install the release at all, on that OS or on every OS. The index only
reaches main after the staging check, but this runs again on main, from
update_package_index.yml, before anything else there.

Only URLs on this repository's releases are fetched: the toolchain's and
probe-rs's own archives are not ours to attach.

The tools checked are the platforms[] entry's toolsDependencies (at their
versions) and its discoveryDependencies (at the newest version in the
index, which is what Boards Manager installs).
"""

import hashlib
import json
import os
import re
import sys
import urllib.request

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PLATFORM_TXT = os.path.join(REPO, "hardware/nxp/mcx/platform.txt")
PACKAGE_INDEX = os.path.join(REPO, "package_nxp_mcx_index.json")
OURS = "https://github.com/teddokano/mcx-arduino-core/releases/download/"


def version_key(v):
    return tuple(int(x) for x in re.findall(r"\d+", v))


def main():
    with open(PLATFORM_TXT) as f:
        version = re.search(r"^version=(\S+)", f.read(), re.M).group(1)
    with open(PACKAGE_INDEX) as f:
        package = json.load(f)["packages"][0]

    entry = [p for p in package["platforms"] if p["version"] == version]
    if not entry:
        print("FAIL no platforms[] entry for %s" % version)
        return 1
    entry = entry[0]

    wanted = []
    for dep in entry.get("toolsDependencies", []):
        wanted += [t for t in package["tools"]
                   if t["name"] == dep["name"] and t["version"] == dep["version"]]
    for dep in entry.get("discoveryDependencies", []):
        found = [t for t in package["tools"] if t["name"] == dep["name"]]
        if found:
            wanted.append(max(found, key=lambda t: version_key(t["version"])))
        else:
            print("FAIL %s: no tools[] entry for discovery %s" % (version, dep["name"]))
            return 1

    failures = 0
    checked = 0
    for tool in wanted:
        for system in tool["systems"]:
            url = system["url"]
            if not url.startswith(OURS):
                continue
            label = "%s %s %s" % (tool["name"], tool["version"], system["host"])
            try:
                with urllib.request.urlopen(url, timeout=120) as r:
                    data = r.read()
            except Exception as e:
                print("FAIL %s: cannot download %s (%s) -- is it attached to the release?" % (label, url, e))
                failures += 1
                continue
            checksum = "SHA-256:" + hashlib.sha256(data).hexdigest()
            if checksum != system["checksum"] or str(len(data)) != system["size"]:
                print("FAIL %s: %s is %s, %d bytes; the index says %s, %s bytes"
                      % (label, url, checksum, len(data), system["checksum"], system["size"]))
                failures += 1
                continue
            print("ok: %s matches the index" % label)
            checked += 1

    if failures:
        print("%d release asset(s) missing or different" % failures)
        return 1
    print("ok: %d release asset(s) of this repository match the index for %s" % (checked, version))
    return 0


if __name__ == "__main__":
    sys.exit(main())
