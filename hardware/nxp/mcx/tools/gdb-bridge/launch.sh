#!/bin/sh
# Copyright (c) 2026 Tedd OKANO
# SPDX-License-Identifier: MIT
#
# Picks the right gdb-bridge binary for this OS/arch and passes everything
# through untouched. Board-agnostic: gdb-bridge reads which board to debug
# from the OpenOCD script boards.txt names for it (see gdb-bridge/src/main.go),
# so adding a board needs no change here.
DIR=$(cd "$(dirname "$0")" && pwd)

case "$(uname -s)" in
    Darwin)
        case "$(uname -m)" in
            arm64) BIN="$DIR/gdb-bridge-darwin-arm64" ;;
            *)     BIN="$DIR/gdb-bridge-darwin-amd64" ;;
        esac
        ;;
    Linux)
        case "$(uname -m)" in
            aarch64|arm64) BIN="$DIR/gdb-bridge-linux-arm64" ;;
            *)             BIN="$DIR/gdb-bridge-linux-amd64" ;;
        esac
        ;;
    *)
        echo "gdb-bridge: unsupported OS: $(uname -s)" >&2
        exit 1
        ;;
esac

# This folder as reached, through the development symlink if there is one,
# for gdb-bridge to find the probe-rs that came with the package beside it
# (findProbeRs()); the binary itself only sees the symlink's target
export MCX_GDB_BRIDGE_DIR="$DIR"
exec "$BIN" "$@"
