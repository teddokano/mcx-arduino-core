#!/usr/bin/env python3
"""Static checks for the mistakes this project has actually made more than once.

Every check here exists because the same slip got through review at least
twice and was caught by a human late -- usually during release prep, once
by a compiler error hours after the fact. None of them need hardware or a
toolchain, so they run on every push.

Run with --release to additionally apply the checks that only make sense
once a version is being released (see check_changelog_heading), and with
--package-index for the one that only update_package_index.yml needs (see
check_package_index_entry).
"""

import argparse
import json
import os
import re
import shlex
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

PLATFORM_DIR = os.path.join(REPO, "hardware/nxp/mcx")
PLATFORM_TXT = os.path.join(REPO, "hardware/nxp/mcx/platform.txt")
BOARDS_TXT = os.path.join(REPO, "hardware/nxp/mcx/boards.txt")
DOXYFILE = os.path.join(REPO, "Doxyfile")
CHANGELOG = os.path.join(REPO, "CHANGELOG.md")
PACKAGE_INDEX = os.path.join(REPO, "package_nxp_mcx_index.json")
ARDUINO_IO_H = os.path.join(REPO, "hardware/nxp/mcx/cores/arduino/arduino_api/arduino_io.h")
PIN_STATE_CPP = os.path.join(REPO, "hardware/nxp/mcx/libraries/mcxPinState/src/PinState.cpp")
CLAUDE_MD = os.path.join(REPO, "CLAUDE.md")

# Sources to scan for the comment-termination bug. Vendor SDK files are
# excluded: they are imported unmodified, so a finding there would be
# neither ours to fix nor a sign of a mistake made here.
SCAN_ROOTS = [
    "hardware/nxp/mcx/cores/arduino/r01lib",
    "hardware/nxp/mcx/cores/arduino/arduino_api",
    "hardware/nxp/mcx/libraries",
    "examples",
]
SCAN_EXTS = (".c", ".cpp", ".h", ".hpp", ".ino")
# Imported unmodified inside a scanned root, for the same reason: lwIP, and
# the MCUXpresso SDK's lwIP port and ENET/PHY drivers, in MCXEthernet.
SCAN_EXCLUDES = [
    "hardware/nxp/mcx/libraries/MCXEthernet/src/" + d
    for d in ("arch", "compat", "lwip", "lwip_src", "mcx_port", "netif")
]


def scan_sources():
    """Yield every source file under SCAN_ROOTS, outside SCAN_EXCLUDES."""
    excludes = {os.path.join(REPO, d) for d in SCAN_EXCLUDES}
    for root in SCAN_ROOTS:
        for dirpath, dirnames, filenames in os.walk(os.path.join(REPO, root)):
            dirnames[:] = [d for d in dirnames if os.path.join(dirpath, d) not in excludes]
            for name in sorted(filenames):
                if name.endswith(SCAN_EXTS):
                    yield os.path.join(dirpath, name)

failures = []
notes = []


def fail(check, message):
    failures.append((check, message))


def read(path):
    with open(path, newline="") as f:
        return f.read()


def platform_version():
    """Return (version, major, minor, patch) as written in platform.txt."""
    text = read(PLATFORM_TXT)

    def field(name):
        m = re.search(r"^%s=(.+)$" % re.escape(name), text, re.MULTILINE)
        return m.group(1).strip() if m else None

    return field("version"), field("version.major"), field("version.minor"), field("version.patch")


def check_version_fields():
    """platform.txt's version= and its split major/minor/patch must agree.

    These are three separate lines maintained by hand because platform.txt
    has no way to split a version string, so they drift silently -- the
    macros built from them (MCX_ARDUINO_CORE_VERSION_*) would then report
    a different version than the package itself claims.
    """
    version, major, minor, patch = platform_version()
    if not version:
        fail("version-fields", "platform.txt has no version= line")
        return
    if None in (major, minor, patch):
        fail("version-fields", "platform.txt is missing one of version.major/minor/patch")
        return

    expected = "%s.%s.%s" % (major, minor, patch)
    if version != expected:
        fail(
            "version-fields",
            "platform.txt version=%s but version.major/minor/patch spell %s" % (version, expected),
        )


def check_doxyfile_version():
    """Doxyfile's PROJECT_NUMBER must match platform.txt's version.

    Bumped by hand at the start of each cycle and forgotten at least once
    (v0.4.1), where it shipped stale into the generated docs.
    """
    version = platform_version()[0]
    text = read(DOXYFILE)
    m = re.search(r'^PROJECT_NUMBER\s*=\s*"?([^"\r\n]*)"?\s*$', text, re.MULTILINE)
    if not m:
        fail("doxyfile-version", "Doxyfile has no PROJECT_NUMBER line")
        return
    found = m.group(1).strip()
    if found != version:
        fail(
            "doxyfile-version",
            'Doxyfile PROJECT_NUMBER is "%s" but platform.txt says %s' % (found, version),
        )


def changelog_top_version():
    """Return the newest ## heading in CHANGELOG.md: a version, or 'Unreleased'."""
    for line in read(CHANGELOG).splitlines():
        m = re.match(r"^##\s*\[([^\]]+)\]", line)
        if m:
            return m.group(1).strip()
    return None


def check_changelog_heading():
    """At release time CHANGELOG's newest heading must name the version being released.

    Only meaningful with --release: during development the newest heading
    is legitimately either [Unreleased] or the *previous* release (before
    any change has been recorded for the new cycle), so there is nothing
    to compare against.
    """
    version = platform_version()[0]
    top = changelog_top_version()
    if top is None:
        fail("changelog-heading", "CHANGELOG.md has no '## [...]' heading")
        return
    if top != version:
        fail(
            "changelog-heading",
            "CHANGELOG.md's newest heading is [%s] but platform.txt says %s -- "
            "confirm [Unreleased] to [%s] before releasing" % (top, version, version),
        )


def check_package_index_entry():
    """package_nxp_mcx_index.json must carry an entry for the version being released.

    update_package_index.yml only rewrites the checksum/size of an entry
    that already exists; it never creates one. Forgetting the placeholder
    made that workflow fail confusingly twice (v0.4.0, v0.4.1).

    Only with --package-index, which that workflow passes, and not part of
    --release: from 0.8.0 the entry goes on the staging-<version> branch
    first and reaches main only after the install has been checked on all
    three OSes, so on main and on the tag it is legitimately missing.
    """
    version = platform_version()[0]
    data = json.loads(read(PACKAGE_INDEX))
    versions = [p.get("version") for p in data["packages"][0]["platforms"]]
    if version not in versions:
        # Entries aren't kept in order (0.6.0 went on the end), so the
        # newest is the highest version, not the first entry.
        fail(
            "package-index-entry",
            "package_nxp_mcx_index.json has no platforms[] entry for %s "
            "(newest is %s) -- add a placeholder entry before running "
            "update_package_index.yml" % (version, package_index_newest() or "none"),
        )


def check_mcx_discovery_tool():
    """mcx-discovery must come from the package index as a tool, matching the committed binaries.

    Until 1.0.0 the platform carried mcx-discovery in its own folder. The
    IDE keeps a discovery running, Windows will not delete a running .exe,
    and so upgrading 0.12.0 to 1.0.0 on Windows failed ("Access is denied")
    while removing the old platform. From 1.0.1 it is a tool of its own
    (see .github/scripts/mcx_discovery_tool.py), which this checks: that
    platform.txt asks for it rather than for a file in the platform, and
    that the index's newest entry was built from tools/mcx-discovery/'s
    binaries as committed.
    """
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mcx_discovery_tool

    text = read(PLATFORM_TXT)
    if not re.search(r"^pluggable_discovery\.required\.\d+=nxp:mcx-discovery\s*$", text, re.M):
        fail("mcx-discovery-tool", "platform.txt does not list nxp:mcx-discovery in pluggable_discovery.required.N")
    if re.search(r"^pluggable_discovery\.\w+\.pattern", text, re.M):
        fail("mcx-discovery-tool", "platform.txt runs a discovery from a pattern; on Windows a running "
             "file inside the platform makes the next upgrade fail -- make it a tool")
    if os.path.exists(os.path.join(PLATFORM_DIR, "tools/mcx-discovery")):
        fail("mcx-discovery-tool", "hardware/nxp/mcx/tools/mcx-discovery/ is back inside the platform")
    for problem in mcx_discovery_tool.check():
        fail("mcx-discovery-tool", problem)
    if not any(m == "mcx-discovery-tool" for m, _ in failures):
        entry = mcx_discovery_tool.newest(mcx_discovery_tool.load_index())
        notes.append("mcx-discovery-tool: platform.txt asks for nxp:mcx-discovery, and the index's %s "
                     "matches the committed binaries" % entry["version"])


def check_package_index_discovery():
    """The release's platforms[] entry must list mcx-discovery in discoveryDependencies.

    Without it Boards Manager installs the platform but not the tool, and
    the IDE no longer tells which board is on a port. Only with
    --package-index, like check_package_index_entry.
    """
    version = platform_version()[0]
    data = json.loads(read(PACKAGE_INDEX))
    for entry in data["packages"][0]["platforms"]:
        if entry.get("version") != version:
            continue
        deps = entry.get("discoveryDependencies") or []
        if {"packager": "nxp", "name": "mcx-discovery"} not in deps:
            fail("package-index-discovery",
                 "platforms[]'s %s entry has no discoveryDependencies "
                 "[{\"packager\": \"nxp\", \"name\": \"mcx-discovery\"}]" % version)


def version_key(v):
    """Sort key for "x.y.z": numbers, not strings (0.13.0 after 0.9.2)."""
    return tuple(int(x) for x in re.findall(r"\d+", v or ""))


def package_index_newest():
    """Return the newest version among package_nxp_mcx_index.json's platforms[]."""
    data = json.loads(read(PACKAGE_INDEX))
    versions = [p.get("version") for p in data["packages"][0]["platforms"]]
    return max(versions, key=version_key) if versions else None


def check_claude_md_versions():
    """CLAUDE.md's "current release" and "in development" lines must name real versions.

    CLAUDE.md keeps only the state that holds now, but the lines are
    edited by hand and fell behind after releases (0.13.0). What they may
    say depends on where in the cycle the branch is, so this checks only
    what holds at every point of it:

    - the current release is the package index's newest entry, or
      platform.txt's version (between the release inventory and the
      staging-<version> branch's entry reaching main, the index on main
      and on the tag still lacks it);
    - the version in development is newer than the current release, and
      platform.txt names either of the two (it is bumped some time after
      the -dev branch is cut), or the version the line says the branch
      will be released as ("出す版は`X.Y.Z`": 0.15.0-dev became 1.0.0);
    - or "in development" says none (from the release until the next
      -dev branch is cut).

    Tags aren't used: CI's checkout doesn't fetch them, and the release
    inventory names the version before its tag exists.
    """
    text = read(CLAUDE_MD)
    m = re.search(r"^- \*\*現在のリリース\*\*: \*\*v(\d+\.\d+\.\d+)\*\*", text, re.MULTILINE)
    if not m:
        fail("claude-md-versions", 'CLAUDE.md has no "- **現在のリリース**: **vX.Y.Z**" line')
        return
    current = m.group(1)
    newest = package_index_newest()
    version = platform_version()[0]
    if current not in (newest, version):
        fail(
            "claude-md-versions",
            "CLAUDE.md's current release is v%s, but the package index's newest entry is %s "
            "and platform.txt says %s" % (current, newest, version),
        )

    m = re.search(r"^- \*\*開発中\*\*: (?:`(\d+\.\d+\.\d+)-dev`|(なし))", text, re.MULTILINE)
    if not m:
        fail(
            "claude-md-versions",
            'CLAUDE.md has no "- **開発中**: `X.Y.Z-dev`" (or "なし") line',
        )
        return
    developing = m.group(1)
    line = text[m.start():text.find("\n", m.start())]
    release_as = re.search(r"出す版は`(\d+\.\d+\.\d+)`", line)
    if developing is None:
        notes.append("claude-md-versions: current release v%s, nothing in development" % current)
        return
    if version_key(developing) <= version_key(current):
        fail(
            "claude-md-versions",
            "CLAUDE.md's version in development (%s) is not newer than its current release (v%s)"
            % (developing, current),
        )
    if release_as and version_key(release_as.group(1)) <= version_key(current):
        fail(
            "claude-md-versions",
            "CLAUDE.md says %s-dev will be released as %s, which is not newer than v%s"
            % (developing, release_as.group(1), current),
        )
    allowed = (developing, current) + ((release_as.group(1),) if release_as else ())
    if version not in allowed:
        fail(
            "claude-md-versions",
            "platform.txt says %s, but CLAUDE.md's current release is v%s and %s is in development"
            % (version, current, developing),
        )
    notes.append(
        "claude-md-versions: current release v%s, %s in development, platform.txt %s"
        % (current, developing, version)
    )


def check_claude_md_pending():
    """No "まだ:" (still to do) item may be left in CLAUDE.md at release.

    Only with --release. Each one has to be done (and removed), moved to
    the next version's items, or put among the pending tasks or known
    limits: the release inventory (release_checklist.md, item 8). Left in
    place, they outlive the release and the state they describe.
    """
    pending = [
        "%d: %s" % (n, line.strip()[:60])
        for n, line in enumerate(read(CLAUDE_MD).splitlines(), 1)
        if re.match(r"^\s*-\s*(?:\*\*)?まだ[^:：\n]{0,30}[:：]", line)
    ]
    for item in pending:
        fail(
            "claude-md-pending",
            'CLAUDE.md still has a "まだ:" item at line %s -- sort it out before releasing '
            "(release_checklist.md, item 8)" % item,
        )


def git(*args):
    """Run git in the repo and return stdout, or None if it fails."""
    try:
        out = subprocess.run(
            ("git",) + args, cwd=REPO, capture_output=True, text=True, check=True
        )
    except (OSError, subprocess.CalledProcessError):
        return None
    return out.stdout.strip()


def doxygen_inputs():
    """Return the paths Doxygen reads, from the Doxyfile's own INPUT tag.

    Read rather than hardcoded so that pointing Doxygen at another
    directory doesn't quietly leave this check watching the old one.
    """
    m = re.search(r"^INPUT\s*=\s*((?:.*\\\n)*.*)$", read(DOXYFILE), re.MULTILINE)
    if not m:
        return None
    return [p for p in m.group(1).replace("\\\n", " ").split() if p]


def check_doxygen_freshness():
    """At release time docs/api/ must be newer than what Doxygen reads.

    Only meaningful with --release: during a development cycle the
    generated output is legitimately behind, because it is regenerated
    once, as a release step. Forgetting that step shipped stale output
    twice -- in v0.4.0 (mcxPinState/version-macro additions missing
    entirely) and v0.4.1 (mcu.cpp's cross-reference line numbers pointing
    at the wrong lines, since SOURCE_BROWSER renders the sources too, so
    even a comment-only edit moves the output).

    Compares commits rather than file timestamps: a fresh checkout gives
    every file the same mtime, so mtimes would say nothing here.
    """
    inputs = doxygen_inputs()
    if inputs is None:
        fail("doxygen-freshness", "could not read INPUT from Doxyfile")
        return

    if git("rev-parse", "--is-shallow-repository") == "true":
        fail(
            "doxygen-freshness",
            "cannot compare commits in a shallow clone -- check out with "
            "fetch-depth: 0 when running the release set",
        )
        return

    docs_commit = git("log", "-1", "--format=%H", "--", "docs/api")
    if not docs_commit:
        fail("doxygen-freshness", "docs/api/ has never been committed")
        return

    # Doxyfile itself counts: changing a setting changes the output just
    # as surely as changing a source file does.
    watched = inputs + ["Doxyfile"]
    changed = git("log", "--oneline", "%s..HEAD" % docs_commit, "--", *watched)
    if changed is None:
        fail("doxygen-freshness", "git log failed while comparing against %s" % docs_commit[:8])
        return
    if changed:
        lines = changed.splitlines()
        shown = "; ".join(lines[:3]) + (" ..." if len(lines) > 3 else "")
        fail(
            "doxygen-freshness",
            "docs/api/ was last regenerated in %s, but %d later commit(s) "
            "changed what Doxygen reads (%s) -- run `doxygen Doxyfile` and "
            "commit the result" % (docs_commit[:8], len(lines), shown),
        )
        return
    notes.append("doxygen-freshness: docs/api/ is current with %s" % ", ".join(watched))


def parse_properties(path):
    """Return the key=value pairs of an Arduino .txt property file."""
    props = {}
    for line in read(path).splitlines():
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        props[key.strip()] = value.strip()
    return props


def board_properties():
    """Return {board_id: {property: value}} from boards.txt."""
    boards = {}
    for key, value in parse_properties(BOARDS_TXT).items():
        board, _, prop = key.partition(".")
        if not prop or board == "menu":
            continue
        boards.setdefault(board, {})[prop] = value
    return boards


def expand(value, props, depth=0):
    """Expand {placeholders} from props, or return None if any cannot be resolved."""
    for _ in range(depth, 8):
        expanded = re.sub(r"\{([^{}]+)\}", lambda m: props.get(m.group(1), m.group(0)), value)
        if expanded == value:
            break
        value = expanded
    return None if "{" in value else value


def platform_path_references():
    """Return {repo-relative path: [where it is written]} for everything the
    platform's own .txt files name inside the platform directory.

    Values are tokenised the way the build system splits them, and a token
    counts only once it expands with no placeholder left -- so build-time
    ones ({build.path}, {compiler.path}) drop out on their own rather than
    needing a list of exceptions here.
    """
    platform_props = parse_properties(PLATFORM_TXT)
    found = {}

    def note(raw, props, origin):
        try:
            tokens = shlex.split(raw, posix=False)
        except ValueError:
            return
        for token in tokens:
            token = token.strip('"')
            resolved = expand(token, props)
            if resolved is None:
                continue
            # Windows overrides are written with backslashes.
            resolved = resolved.replace("\\", "/")
            if not resolved.startswith(PLATFORM_DIR + "/"):
                continue
            rel = os.path.relpath(resolved, REPO)
            found.setdefault(rel, []).append(origin)

    for board, board_props in sorted(board_properties().items()):
        props = dict(platform_props)
        props.update(board_props)
        props["runtime.platform.path"] = PLATFORM_DIR
        for name, sub in (("build.variant", "variants"), ("build.core", "cores")):
            if props.get(name):
                props["%s.path" % name] = os.path.join(PLATFORM_DIR, sub, props[name])

        for key, value in sorted(list(platform_props.items()) + list(board_props.items())):
            note(value, props, "%s: %s" % (board, key))

        # A Tools-menu option overrides board properties
        # (<board>.menu.<menu>.<option>.<property>), such as FRDM-MCXA153's
        # EEPROM > None naming its own linker script: every option's files
        # count too, with the platform's recipes expanded under it
        options = {}
        for key, value in board_props.items():
            parts = key.split(".", 3)
            if len(parts) == 4 and parts[0] == "menu":
                options.setdefault((parts[1], parts[2]), {})[parts[3]] = value
        for (menu, option), overrides in sorted(options.items()):
            option_props = dict(props)
            option_props.update(overrides)
            origin = "%s: menu.%s.%s" % (board, menu, option)
            for key, value in sorted(list(platform_props.items()) + list(overrides.items())):
                note(value, option_props, "%s (%s)" % (origin, key))

        # cortex-debug and arduino-cli both pass the scripts directory and
        # the script name separately (-s DIR -f FILE), so neither property
        # names a complete path on its own.
        scripts_dir = expand(props.get("debug.server.openocd.scripts_dir", ""), props)
        script = props.get("debug.server.openocd.script")
        if scripts_dir and script:
            note(os.path.join(scripts_dir, script), props, "%s: debug.server.openocd.script" % board)

    return found


def check_platform_paths():
    """Every file boards.txt/platform.txt names inside the platform must exist and be tracked.

    Tracked is the half that matters. The release zip is built by
    `git archive HEAD:hardware/nxp/mcx`, so an untracked file is simply
    absent from it -- while the local development symlink points at the
    working tree and still finds it. Local verification passes and only the
    shipped package is broken. That very nearly happened to
    gdb-bridge-windows-amd64.exe, which the user's global `*.exe` ignore
    rule kept out of the index; had it gone unnoticed, Windows users would
    have got a release whose debugger could not start.
    """
    listing = git("ls-files", "hardware/nxp/mcx")
    if listing is None:
        fail("platform-paths", "git ls-files failed")
        return
    tracked = set(listing.splitlines())

    references = platform_path_references()
    if not references:
        fail("platform-paths", "found no platform paths to check -- has the property syntax changed?")
        return

    for rel, origins in sorted(references.items()):
        where = ", ".join(sorted(set(origins)))
        absolute = os.path.join(REPO, rel)
        is_dir = os.path.isdir(absolute)
        if not os.path.exists(absolute):
            fail("platform-paths", "%s does not exist (named by %s)" % (rel, where))
            continue
        if is_dir:
            if not any(t.startswith(rel.rstrip("/") + "/") for t in tracked):
                fail("platform-paths", "%s holds no tracked files (named by %s)" % (rel, where))
        elif rel not in tracked:
            fail(
                "platform-paths",
                "%s exists but is not tracked by git, so it will be missing from the "
                "release zip (named by %s)" % (rel, where),
            )
    notes.append("platform-paths: %d path(s) named by boards.txt/platform.txt exist and are tracked"
                 % len(references))


def check_llms_txt():
    """docs/llms.txt must link only to files the repository tracks, and to every pin mapping.

    Its links are absolute URLs into `main` (raw.githubusercontent.com) and
    into GitHub Pages, which serves `main`'s docs/. Neither is followed by
    anything else in the repo, so a renamed or removed document would leave
    a dead link that shows only after the release reaches `main`. A new
    board's PIN_MAPPING_*.md not listed there would be missed the same way.
    """
    rel_llms = "docs/llms.txt"
    listing = git("ls-files")
    if listing is None:
        fail("llms-links", "git ls-files failed")
        return
    tracked = set(listing.splitlines())
    if rel_llms not in tracked:
        fail("llms-links", "%s is missing or not tracked by git" % rel_llms)
        return

    raw = "https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/"
    pages = "https://teddokano.github.io/mcx-arduino-core/"
    urls = re.findall(r"\]\((\S+?)\)", read(os.path.join(REPO, rel_llms)))
    if not urls:
        fail("llms-links", "found no links in %s -- has its format changed?" % rel_llms)
        return

    linked = set()
    for url in urls:
        if url.startswith(raw):
            rel = url[len(raw):]
        elif url.startswith(pages):
            rel = "docs/" + url[len(pages):]
            if rel.endswith("/"):
                rel += "index.html"
        else:
            fail("llms-links", "%s links outside main and its Pages: %s" % (rel_llms, url))
            continue
        if rel not in tracked:
            fail("llms-links", "%s links to %s, which the repository does not track" % (rel_llms, rel))
        linked.add(rel)

    for rel in sorted(t for t in tracked if re.fullmatch(r"PIN_MAPPING_\w+\.md", t)):
        if rel not in linked:
            fail("llms-links", "%s does not list %s" % (rel_llms, rel))
    notes.append("llms-links: %d link(s) in %s point at tracked files" % (len(urls), rel_llms))


# The release zip is `git archive` of hardware/nxp/mcx/ alone, so the
# package carries its own copies of these; the ones at the top of the
# repository are where they are edited (GitHub reads the license there).
LICENSE_DOCS = ["LICENSE", "THIRD_PARTY_NOTICES.md"]


def check_license_copies():
    """hardware/nxp/mcx/ must hold tracked, byte-identical copies of the top-level license documents."""
    listing = git("ls-files")
    if listing is None:
        fail("license-copies", "git ls-files failed")
        return
    tracked = set(listing.splitlines())
    for name in LICENSE_DOCS:
        copy = "hardware/nxp/mcx/" + name
        if copy not in tracked:
            fail("license-copies", "%s is missing or not tracked by git, so the release zip would lack it" % copy)
            continue
        if read(os.path.join(REPO, name)) != read(os.path.join(REPO, copy)):
            fail("license-copies", "%s differs from %s; copy it over with `cp %s %s`" % (copy, name, name, copy))
    notes.append("license-copies: %s in hardware/nxp/mcx/ match the top level" % " and ".join(LICENSE_DOCS))


def scan_comment_terminators(path):
    """Yield (line_no, line) where a block comment ends mid-line on a continuation line.

    The bug this catches: writing something like `ARD_D*/ARD_A*` inside a
    /** ... */ block. The `*/` in the middle closes the comment early, so
    the rest of the prose becomes code and the build breaks somewhere that
    reads nothing like the actual mistake. Hit at least four separate times
    here, each time only found by a compiler error.

    A block comment that ends mid-line is legal and common on a *single*
    line (`/* n */ int n;`), so only continuation lines -- ones already
    inside a comment when the line started -- are flagged.
    """
    text = read(path)
    in_block = False
    for line_no, line in enumerate(text.splitlines(), 1):
        started_inside = in_block
        i = 0
        flagged = False
        while i < len(line):
            if in_block:
                end = line.find("*/", i)
                if end < 0:
                    break
                in_block = False
                i = end + 2
                # Only a comment we were already inside when the line began
                # can be the prose-interrupted-by-*/ case.
                if started_inside and line[i:].strip() and not flagged:
                    yield line_no, line
                    flagged = True
            else:
                nxt = min(
                    [p for p in (line.find("/*", i), line.find("//", i), line.find('"', i)) if p >= 0]
                    or [-1]
                )
                if nxt < 0:
                    break
                if line.startswith("//", nxt):
                    break
                if line.startswith("/*", nxt):
                    in_block = True
                    i = nxt + 2
                else:
                    # Step over a string literal so a "*/" inside one is
                    # not mistaken for comment structure.
                    i = nxt + 1
                    while i < len(line):
                        if line[i] == "\\":
                            i += 2
                            continue
                        if line[i] == '"':
                            i += 1
                            break
                        i += 1


def check_comment_terminators():
    hits = []
    for path in scan_sources():
        for line_no, line in scan_comment_terminators(path):
            hits.append((os.path.relpath(path, REPO), line_no, line.strip()))
    for rel, line_no, line in hits:
        fail("comment-terminator", "%s:%d ends a block comment mid-line: %s" % (rel, line_no, line))
    notes.append("comment-terminator: scanned for early '*/' in block comments")


# Macros that name one board or chip. MCXC444's are left out: the chains
# that test only it split the Kinetis peripherals from the LPI2C/LPSPI ones
# every other chip shares, so their #else is a peripheral family, not a
# guess at which board it is.
BOARD_MACRO = re.compile(r"\b(?:CPU_MCX(?!C444)\w+|(?:ARDUINO_)?FRDM_MCX(?!C444)\w+)\b")
DIRECTIVE = re.compile(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)")


def scan_board_fallbacks(path):
    """Yield the line numbers of board #if chains whose #else is not an #error.

    `#if defined(FRDM_MCXN947) ... #else ... #endif` was written with two
    boards in mind: the #else meant "the other one". A third board then
    builds without complaint and silently takes the other board's settings
    (21 such chains were found before adding the FRDM-MCXA156). Or it
    fails far from the cause: EEPROM.cpp would have sent an A15x chip down
    the N947's flash-driver calls. Naming every board with
    #elif and ending the chain in #error makes a new board stop at each one.
    """
    lines = read(path).splitlines()
    stack = []
    for line_no, line in enumerate(lines, 1):
        m = DIRECTIVE.match(line)
        if not m:
            continue
        kind, rest = m.groups()
        if kind in ("if", "ifdef", "ifndef"):
            stack.append({"start": line_no, "board": bool(BOARD_MACRO.search(rest)), "else": None})
        elif not stack:
            continue
        elif kind == "elif":
            stack[-1]["board"] |= bool(BOARD_MACRO.search(rest))
        elif kind == "else":
            stack[-1]["else"] = line_no
        else:
            chain = stack.pop()
            if not (chain["board"] and chain["else"]):
                continue
            body = [b.strip() for b in lines[chain["else"]:line_no - 1]]
            body = [b for b in body if b and not b.startswith("//")]
            if not (body and re.match(r"#\s*error\b", body[0])):
                yield chain["start"]


def check_board_fallbacks():
    hits = []
    for path in scan_sources():
        for line_no in scan_board_fallbacks(path):
            hits.append((os.path.relpath(path, REPO), line_no))
    for rel, line_no in hits:
        fail("board-fallback", "%s:%d tests for a board and falls back to #else; name each board "
             "with #elif and end with #else #error" % (rel, line_no))
    notes.append("board-fallback: every board #if chain names its boards and ends in #error")


def parse_pin_by_number():
    """Return the identifier sequence in arduino_io.h's arduino_pin_by_number[]."""
    text = read(ARDUINO_IO_H)
    m = re.search(r"arduino_pin_by_number\s*\[\s*\]\s*=\s*\{(.*?)\}\s*;", text, re.DOTALL)
    if not m:
        return None
    # Board #if lines inside the table (FRDM-MCXC444 has no PWM0-PWM5) and
    # comments are not entries: keep only the names, every board's together
    body = re.sub(r"//[^\n]*", "", m.group(1))
    body = "\n".join(line for line in body.splitlines() if not line.lstrip().startswith("#"))
    return re.findall(r"[A-Za-z_][A-Za-z0-9_]*", body)


def parse_alias_names():
    """Return the string sequence in PinState.cpp's ALIAS_NAMES[]."""
    text = read(PIN_STATE_CPP)
    m = re.search(r"ALIAS_NAMES\s*\[\s*\]\s*=\s*\{(.*?)\}\s*;", text, re.DOTALL)
    if not m:
        return None
    return re.findall(r'"([^"]*)"', m.group(1))


def check_mcxpinstate_aliases():
    """mcxPinState's ALIAS_NAMES[] must name arduino_pin_by_number[]'s entries, in order.

    PinState.cpp already static_asserts that the two have the same length,
    which catches an added or removed pin. It cannot catch a reordering or
    a renamed pin -- same count, wrong labels -- which until now was left
    to a manual diff at each release. That is what this closes.
    """
    pins = parse_pin_by_number()
    aliases = parse_alias_names()
    if pins is None:
        fail("mcxpinstate-aliases", "could not find arduino_pin_by_number[] in arduino_io.h")
        return
    if aliases is None:
        fail("mcxpinstate-aliases", "could not find ALIAS_NAMES[] in PinState.cpp")
        return

    if len(pins) != len(aliases):
        fail(
            "mcxpinstate-aliases",
            "arduino_pin_by_number[] has %d entries but ALIAS_NAMES[] has %d"
            % (len(pins), len(aliases)),
        )
        return

    for idx, (pin, alias) in enumerate(zip(pins, aliases)):
        if pin != alias:
            fail(
                "mcxpinstate-aliases",
                "entry %d: arduino_pin_by_number[] has %s but ALIAS_NAMES[] has \"%s\" -- "
                "mcxPinState would label that pin wrongly" % (idx, pin, alias),
            )
    notes.append("mcxpinstate-aliases: %d pin names match in order" % len(pins))


def check_mcxpinstate_verified_against():
    """At release time mcxPinState's verified-against constant must name this version.

    Only meaningful with --release: mid-cycle the constant is legitimately
    behind until someone re-checks the tables.

    Two things ride on it. The #warning PinState.cpp raises when the core
    outruns the constant does not fail a build, and it is emitted in
    *users'* builds too -- shipping a stale constant means everyone who
    compiles an mcxPinState example sees it. And bumping it is the only
    record that KNOWN_INSTANCES was looked at: ALIAS_NAMES is compared
    mechanically on every push (check_mcxpinstate_aliases), but the
    instance table -- which peripheral owns which pins -- is checked
    nowhere else.
    """
    _, major, minor, patch = platform_version()
    m = re.search(
        r"#define\s+MCXPINSTATE_VERIFIED_AGAINST\s+MCX_ARDUINO_CORE_VERSION_VAL"
        r"\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)",
        read(PIN_STATE_CPP),
    )
    if not m:
        fail("mcxpinstate-verified", "could not find MCXPINSTATE_VERIFIED_AGAINST in PinState.cpp")
        return

    found = ".".join(m.groups())
    expected = "%s.%s.%s" % (major, minor, patch)
    if found != expected:
        fail(
            "mcxpinstate-verified",
            "PinState.cpp was last verified against %s but this release is %s -- re-check "
            "ALIAS_NAMES/KNOWN_INSTANCES against the current arduino_io.h and bump "
            "MCXPINSTATE_VERIFIED_AGAINST, in the bundled copy and in the mcxPinState "
            "repository both" % (found, expected),
        )
        return
    notes.append("mcxpinstate-verified: tables recorded as verified against %s" % found)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--release",
        action="store_true",
        help="also run the checks that only apply to a version being released",
    )
    parser.add_argument(
        "--package-index",
        action="store_true",
        help="also check that package_nxp_mcx_index.json has an entry for this "
        "version (update_package_index.yml, which only rewrites an existing one)",
    )
    args = parser.parse_args()

    check_version_fields()
    check_doxyfile_version()
    check_platform_paths()
    check_llms_txt()
    check_license_copies()
    check_comment_terminators()
    check_board_fallbacks()
    check_mcxpinstate_aliases()
    check_claude_md_versions()
    check_mcx_discovery_tool()

    if args.release:
        check_changelog_heading()
        check_doxygen_freshness()
        check_mcxpinstate_verified_against()
        check_claude_md_pending()
    if args.package_index:
        check_package_index_entry()
        check_package_index_discovery()

    for note in notes:
        print("ok: %s" % note)

    if failures:
        print()
        for check, message in failures:
            print("FAIL [%s] %s" % (check, message))
        print()
        print("%d check(s) failed" % len(failures))
        return 1

    print("ok: all repo hygiene checks passed%s" % ("" if args.release else " (non-release set)"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
