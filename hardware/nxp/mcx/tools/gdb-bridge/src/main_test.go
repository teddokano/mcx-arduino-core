// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT

package main

import (
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"testing"
)

// The table `LinkServer probes` printed (LinkServer 26.6) with an
// FRDM-MCXA153 and an FRDM-MCXN947 plugged in.
const twoKinds = `  #  Description                                    Serial         Device    Board         Capabilities
---  ---------------------------------------------  -------------  --------  ------------  ----------------
  1  MCU-LINK FRDM-MCXA153 (r0E7) CMSIS-DAP V3.167  PZU5XXMWG442Y  MCXA153   FRDM-MCXA153  DEBUG, VCOM, SIO
  2  MCU-LINK FRDM-MCXN947 (r0E7) CMSIS-DAP V3.128  UENBVJCYVDM5J  MCXN947   FRDM-MCXN947  DEBUG, VCOM, SIO
`

// fakeLinkServer writes a stand-in for LinkServer that prints output for
// `probes`, and returns its path.
func fakeLinkServer(t *testing.T, output string) string {
	t.Helper()
	if runtime.GOOS == "windows" {
		t.Skip("the fake LinkServer is a shell script")
	}
	dir := t.TempDir()
	data := filepath.Join(dir, "probes.txt")
	if err := os.WriteFile(data, []byte(output), 0o644); err != nil {
		t.Fatal(err)
	}
	exe := filepath.Join(dir, "LinkServer")
	script := "#!/bin/sh\ncat '" + data + "'\n"
	if err := os.WriteFile(exe, []byte(script), 0o755); err != nil {
		t.Fatal(err)
	}
	return exe
}

// fakeVersion writes a stand-in for LinkServer that answers --version as
// the given version does, and returns its path.
func fakeVersion(t *testing.T, version string) string {
	t.Helper()
	return fakeLinkServer(t, "LinkServer v"+version+" [Build 1] [2026-01-01 00:00:00]\n")
}

func TestPickLinkServer(t *testing.T) {
	bad := fakeVersion(t, "26.9.130")
	good := fakeVersion(t, "26.6.137")
	older := fakeVersion(t, "25.6.131")

	cases := []struct {
		name     string
		installs []string
		device   string
		want     string
	}{
		{"A153 passes over 26.9", []string{bad, good, older}, "MCXA153:FRDM-MCXA153", good},
		{"A153 with only 26.9 still gets it", []string{bad}, "MCXA153:FRDM-MCXA153", bad},
		{"A153 keeps the newest when it is fine", []string{good, older}, "MCXA153:FRDM-MCXA153", good},
		{"N947 passes over 26.9 too, to share A153's version", []string{bad, good}, "MCXN947:FRDM-MCXN947", good},
		{"N947 with only 26.9 gets it", []string{bad}, "MCXN947:FRDM-MCXN947", bad},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := pickLinkServer(c.installs, c.device); got != c.want {
				t.Errorf("got %s, want %s", got, c.want)
			}
		})
	}
}

func TestListProbes(t *testing.T) {
	got := listProbes(fakeLinkServer(t, twoKinds))
	want := []linkProbe{{"PZU5XXMWG442Y", "MCXA153"}, {"UENBVJCYVDM5J", "MCXN947"}}
	if len(got) != len(want) {
		t.Fatalf("got %v, want %v", got, want)
	}
	for i := range want {
		if got[i] != want[i] {
			t.Errorf("row %d: got %v, want %v", i, got[i], want[i])
		}
	}
}

func TestListProbesTableTwice(t *testing.T) {
	// Seen once when checking by hand: the table can come out on stdout and
	// stderr both, and CombinedOutput then has it twice.
	got := listProbes(fakeLinkServer(t, twoKinds+twoKinds))
	if len(got) != 2 {
		t.Fatalf("got %v, want the two probes once each", got)
	}
}

func TestProbeFor(t *testing.T) {
	twoSame := strings.Replace(twoKinds,
		"MCU-LINK FRDM-MCXN947 (r0E7) CMSIS-DAP V3.128  UENBVJCYVDM5J  MCXN947   FRDM-MCXN947",
		"MCU-LINK FRDM-MCXA153 (r0E7) CMSIS-DAP V3.167  ABCDEFGHIJKLM  MCXA153   FRDM-MCXA153", 1)
	unidentified := strings.Replace(twoKinds, "UENBVJCYVDM5J  MCXN947   FRDM-MCXN947",
		"UENBVJCYVDM5J                          ", 1)
	oneProbe := strings.Join(strings.Split(twoKinds, "\n")[:3], "\n") + "\n"
	// The FRDM-MCXA156's probe as `LinkServer probes` (26.6) printed it: no
	// board name, and nothing in the Device and Board columns.
	withA156 := twoKinds +
		"  3  MCU-LINK on-board (r0E7) CMSIS-DAP V3.128       TRCY3KVQCH3R3                          DEBUG, VCOM, SIO\n"
	twoUnidentified := strings.Replace(unidentified, "MCXA153   FRDM-MCXA153", "                      ", 1)

	cases := []struct {
		name, output, device, want string
		wantErr                    string
	}{
		{"A153 of two kinds", twoKinds, "MCXA153:FRDM-MCXA153", "PZU5XXMWG442Y", ""},
		{"N947 of two kinds", twoKinds, "MCXN947:FRDM-MCXN947", "UENBVJCYVDM5J", ""},
		{"one probe is left to LinkServer", oneProbe, "MCXN947:FRDM-MCXN947", "", ""},
		{"two of the same kind", twoSame, "MCXA153:FRDM-MCXA153", "", "2 boards with an MCXA153"},
		{"no probe on that chip", twoKinds, "MCXC444:FRDM-MCXC444", "", "none of them reports an MCXC444"},
		{"the one probe with no chip is taken", unidentified, "MCXN947:FRDM-MCXN947", "UENBVJCYVDM5J", ""},
		{"a probe reporting the chip wins over one with none", unidentified, "MCXA153:FRDM-MCXA153", "PZU5XXMWG442Y", ""},
		{"A156 among A153 and N947", withA156, "MCXA156:FRDM-MCXA156", "TRCY3KVQCH3R3", ""},
		{"A153 is still found with an A156 connected", withA156, "MCXA153:FRDM-MCXA153", "PZU5XXMWG442Y", ""},
		{"two probes with no chip", twoUnidentified, "MCXA156:FRDM-MCXA156", "", "2 (probes PZU5XXMWG442Y, UENBVJCYVDM5J) do not say"},
		{"unreadable output is left to LinkServer", "Error: something else\n", "MCXA153:FRDM-MCXA153", "", ""},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, err := probeFor(fakeLinkServer(t, c.output), c.device)
			if c.wantErr != "" {
				if err == nil || !strings.Contains(err.Error(), c.wantErr) {
					t.Fatalf("got error %v, want one containing %q", err, c.wantErr)
				}
				return
			}
			if err != nil {
				t.Fatalf("unexpected error: %v", err)
			}
			if got != c.want {
				t.Errorf("got %q, want %q", got, c.want)
			}
		})
	}
}

// The version comes from the folder's name, through a symlink too, and the
// executable (which here would answer something else) is not started.
func TestLinkServerVersionFromFolder(t *testing.T) {
	if runtime.GOOS == "windows" {
		t.Skip("symlinks need a privilege on Windows")
	}
	root := t.TempDir()
	dir := filepath.Join(root, "LinkServer_26.9.130")
	if err := os.Rename(filepath.Dir(fakeVersion(t, "1.2.3")), dir); err != nil {
		t.Fatal(err)
	}
	link := filepath.Join(root, "LinkServer")
	if err := os.Symlink(dir, link); err != nil {
		t.Fatal(err)
	}
	for _, d := range []string{dir, link} {
		if v := linkServerVersion(filepath.Join(d, "LinkServer")); v != "26.9.130" {
			t.Errorf("%s: got %q", d, v)
		}
	}
	if v := linkServerVersion(fakeVersion(t, "26.6.137")); v != "26.6.137" {
		t.Errorf("no version in the folder's name: got %q", v)
	}
}
