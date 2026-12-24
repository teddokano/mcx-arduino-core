// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT

// gdb-bridge masquerades as "openocd" for the two different ways this
// project's tooling ends up launching it, because arduino-cli's debug
// support and Arduino IDE 2's bundled cortex-debug extension both only know
// how to drive something called "openocd" -- the path to that executable
// is configurable, but the tool it names is not. This program actually
// launches NXP LinkServer's own gdbserver (which has correct, vendor-
// maintained support for the MCX chips this core targets, unlike upstream
// OpenOCD, which has none) and relays gdb's traffic to it.
//
// Usage: gdb-bridge [<LinkServer DEVICE>] [openocd-style args...]
//
// Everything but the optional leading DEVICE comes from whichever tool
// invoked us, and is real OpenOCD command-line syntax we don't implement.
// Almost all of it is ignored, except two details that matter. (A third
// thing, which probe to use when several boards are plugged in, comes from
// LinkServer rather than from the arguments; see probeFor().)
//
// First, the board. Both launch paths pass the configured OpenOCD script
// -- cortex-debug as `-s <dir> -f <script>`, arduino-cli as `-s "<dir>"
// --file "<script>"` (verified in arduino-cli's own service_debug.go) --
// and boards.txt gives each board its own script file carrying a
// `gdb-bridge-device:` line. Reading the board out of there is what keeps
// this one binary board-agnostic: adding a board means a new .cfg and two
// boards.txt lines, with no new executable and no new launcher script.
// A DEVICE given as the first argument overrides it, which is only useful
// when running this by hand to diagnose something.
//
// Second, the port. cortex-debug (Arduino IDE 2's debug UI) picks its own
// GDB port and passes it as `-c "gdb_port N"`, then waits for a log line
// matching `Listening on port N for gdb connections` before it will
// connect. So in that mode we must bind exactly the port it chose and
// print a matching line -- see announceAfter and runServerMode() below. arduino-cli's own `debug` CLI
// command works differently: it pipes gdb directly to our stdin/stdout
// instead of dialing a port, which needs no such announcement (see
// relayPiped()).
package main

import (
	"bufio"
	"fmt"
	"io"
	"net"
	"os"
	"os/exec"
	"os/signal"
	"path/filepath"
	"regexp"
	"runtime"
	"sort"
	"strconv"
	"strings"
	"sync"
	"syscall"
	"time"
)

// deviceDirective is the key gdb-bridge looks for in the OpenOCD script
// boards.txt points each board at. It sits behind a `#` so the file stays
// a valid (and inert) OpenOCD script, which matters only because Arduino
// IDE 2 refuses to start a debug session unless one is configured.
const deviceDirective = "gdb-bridge-device:"

// deviceFromScripts digs the LinkServer DEVICE string out of the OpenOCD
// script the invoking tool passed. Accepts both spellings of each flag:
// cortex-debug uses -s/-f, arduino-cli uses -s/--file.
func deviceFromScripts(args []string) (string, error) {
	var scriptsDir string
	var scripts []string
	for i := 0; i < len(args); i++ {
		switch args[i] {
		case "-s", "--search":
			if i+1 < len(args) {
				scriptsDir = args[i+1]
				i++
			}
		case "-f", "--file":
			if i+1 < len(args) {
				scripts = append(scripts, args[i+1])
				i++
			}
		}
	}
	if len(scripts) == 0 {
		return "", fmt.Errorf("no OpenOCD script argument (-f/--file) to read the board from")
	}
	for _, script := range scripts {
		for _, path := range scriptCandidates(script, scriptsDir) {
			data, err := os.ReadFile(path)
			if err != nil {
				continue
			}
			for _, line := range strings.Split(string(data), "\n") {
				if idx := strings.Index(line, deviceDirective); idx >= 0 {
					device := strings.TrimSpace(line[idx+len(deviceDirective):])
					if device != "" {
						return device, nil
					}
				}
			}
		}
	}
	return "", fmt.Errorf("no %q line in %s (searched -s %q and %s)",
		deviceDirective, strings.Join(scripts, ", "), scriptsDir, exeDir())
}

// exeDir is where this binary lives, which is also where the board .cfg
// files sit. Returns "" if it cannot be determined.
func exeDir() string {
	exe, err := os.Executable()
	if err != nil {
		return ""
	}
	if resolved, err := filepath.EvalSymlinks(exe); err == nil {
		exe = resolved
	}
	return filepath.Dir(exe)
}

// scriptCandidates lists where to look for an OpenOCD script named on the
// command line, in the order to try.
//
// Looking next to this binary is what makes the Arduino IDE work. Its
// cortex-debug points -s at the *sketch build* directory and prepends its
// own helper script, so the board .cfg that boards.txt names arrives as a
// bare filename that -s cannot resolve -- boards.txt's own scripts_dir is
// never passed through. The .cfg does sit beside this binary, and that is
// a layout this repository controls. arduino-cli, by contrast, passes our
// scripts_dir as -s, so that case resolves on the first candidate.
func scriptCandidates(script, scriptsDir string) []string {
	if filepath.IsAbs(script) {
		return []string{script}
	}
	var paths []string
	if scriptsDir != "" {
		paths = append(paths, filepath.Join(scriptsDir, script))
	}
	paths = append(paths, script)
	if dir := exeDir(); dir != "" {
		paths = append(paths, filepath.Join(dir, script))
	}
	return paths
}

func main() {
	// A leading argument that isn't a flag is an explicit DEVICE override,
	// for running this by hand. Otherwise the board comes from the script
	// the invoking tool named -- see the usage comment above.
	var device string
	toolArgs := os.Args[1:]
	announceInTime(toolArgs)
	if len(toolArgs) > 0 && !strings.HasPrefix(toolArgs[0], "-") {
		device = toolArgs[0]
		toolArgs = toolArgs[1:]
	} else {
		// Tools > Upload method > probe-rs: its .cfg names the chip for it
		if chip := scriptDirective(toolArgs, probeRsChipDirective); chip != "" {
			runProbeRs(chip, scriptDirective(toolArgs, boardDirective), toolArgs)
			return
		}
		var err error
		device, err = deviceFromScripts(toolArgs)
		if err != nil {
			fmt.Fprintln(os.Stderr, "gdb-bridge: could not determine which board to debug:", err)
			fmt.Fprintln(os.Stderr, "gdb-bridge: usage: gdb-bridge [<LinkServer DEVICE>] [openocd-style args...]")
			os.Exit(1)
		}
	}

	linkserver, err := findLinkServer(device)
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: LinkServer not found. Install it from https://www.nxp.com/linkserver")
		// probe-rs, which comes with the package, debugs these boards
		// (the FRDM-MCXN236 needs a probe-rs newer than 0.32.0)
		switch chipOf(device) {
		case "MCXA153", "MCXA156", "MCXN947":
			fmt.Fprintln(os.Stderr, "gdb-bridge: or debug without it: Tools > Upload method > probe-rs (probe-rs comes with this board package)")
		}
		os.Exit(1)
	}

	probe, err := probeFor(linkserver, device)
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge:", err)
		os.Exit(1)
	}

	lsPort, lsListener, err := reserveFreePort()
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: could not reserve a local TCP port:", err)
		os.Exit(1)
	}
	lsListener.Close() // released for LinkServer to bind -- see reserveFreePort's doc comment

	lsArgs := []string{"gdbserver"}
	if probe != "" {
		lsArgs = append(lsArgs, "--probe", probe)
	}
	lsArgs = append(lsArgs, device,
		"--gdb-port", strconv.Itoa(lsPort),
		"--semihost-port", "-1", // this core's I/O goes over Serial, not semihosting
	)
	cmd := exec.Command(linkserver, lsArgs...)
	// LinkServer's gdbserver ends its whole session -- not just the
	// connection -- the moment its first TCP client disconnects, so
	// readiness can't be checked by connect-then-close (that disconnect
	// alone was enough to make LinkServer shut down before any real client
	// got a chance, confirmed the hard way against real hardware). Watch
	// its own stdout for the ready line instead, and never close a
	// connection to it before the real client's connection is done.
	stdout, err := cmd.StdoutPipe()
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: failed to pipe LinkServer's stdout:", err)
		os.Exit(1)
	}
	cmd.Stderr = os.Stderr
	if err := cmd.Start(); err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: failed to start LinkServer:", err)
		os.Exit(1)
	}
	defer killProcess(cmd)
	setupSignalCleanup(cmd)

	ready := watchForReady(stdout, os.Stderr, "GDB server listening")
	select {
	case ok := <-ready:
		if !ok {
			fmt.Fprintln(os.Stderr, "gdb-bridge: LinkServer's gdbserver exited before becoming ready")
			os.Exit(1)
		}
	case <-time.After(15 * time.Second):
		fmt.Fprintln(os.Stderr, "gdb-bridge: LinkServer's gdbserver never came up")
		os.Exit(1)
	}

	serve(lsPort, toolArgs)
}

// serve relays gdb to the gdbserver listening on serverPort (LinkServer's
// or probe-rs's) for as long as the session lasts.
func serve(serverPort int, toolArgs []string) {
	if idePort, ok := findGdbPortArg(toolArgs); ok {
		// Arduino IDE 2 / cortex-debug mode: it's waiting for us to listen
		// on idePort and announce it; each accepted client connection dials
		// the gdbserver fresh.
		runServerMode(idePort, serverPort)
		return
	}

	// arduino-cli `debug` CLI mode: gdb is piping directly to our own
	// stdin/stdout. Dial the gdbserver once and hold that single
	// connection for the whole session.
	conn, err := net.Dial("tcp", fmt.Sprintf("127.0.0.1:%d", serverPort))
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: could not reach the gdbserver:", err)
		os.Exit(1)
	}
	defer conn.Close()
	relay(os.Stdin, os.Stdout, conn)
}

// runProbeRs is main() for the probe-rs backend (probers.go).
func runProbeRs(chip, board string, toolArgs []string) {
	probeRs, err := findProbeRs()
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: probe-rs not found. Install it from https://probe.rs, "+
			"or choose Tools > Upload method > LinkServer")
		os.Exit(1)
	}
	fmt.Fprintln(os.Stderr, "gdb-bridge: using", probeRs)
	// probe-rs 0.32.0 starts its gdb server for the FRDM-MCXN236, but gdb's
	// `load` then fails and the session ends with nothing said about why
	// (uploading works). Say so, and how to debug it, instead
	if upTo := scriptDirective(toolArgs, probeRsDebugBrokenDirective); upTo != "" {
		if v := probeRsVersion(probeRs); debugBroken(v, upTo) {
			fmt.Fprintf(os.Stderr, "gdb-bridge: probe-rs %s can't debug the %s (uploading works). "+
				"To debug it, choose Tools > Upload method > LinkServer\n", v, board)
			os.Exit(1)
		}
	}
	out, _ := exec.Command(probeRs, "list").CombinedOutput()
	selector, err := pickRsProbe(parseRsProbes(string(out)), board)
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge:", err)
		os.Exit(1)
	}

	port, listener, err := reserveFreePort()
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: could not reserve a local TCP port:", err)
		os.Exit(1)
	}
	listener.Close() // released for probe-rs to bind, as for LinkServer

	// The server resets and halts the chip as it starts (--reset-halt), and
	// is started once more if that fails. On an FRDM-MCXN947 running a
	// sketch, probe-rs 0.32.0's reset-and-halt fails every time (its read
	// of AIRCR gets a FAULT), and the next one, right after, succeeds:
	// without this, every other debug session failed to start. A halted
	// chip suits cortex-debug, which resets it and loads the sketch itself
	var cmd *exec.Cmd
	for attempt := 1; ; attempt++ {
		var ready <-chan bool
		cmd, ready, err = startProbeRs(probeRs, chip, selector, port)
		if err != nil {
			fmt.Fprintln(os.Stderr, "gdb-bridge: failed to start probe-rs:", err)
			os.Exit(1)
		}
		up := false
		select {
		case up = <-ready:
		case <-time.After(15 * time.Second):
		}
		if up {
			break
		}
		killProcess(cmd)
		if attempt == 2 {
			fmt.Fprintln(os.Stderr, "gdb-bridge: probe-rs's gdb server did not come up")
			os.Exit(1)
		}
		fmt.Fprintln(os.Stderr, "gdb-bridge: probe-rs's gdb server did not come up; starting it again")
	}
	defer killProcess(cmd)
	setupSignalCleanup(cmd)

	serve(port, toolArgs)
}

// probeFor picks the debug probe to hand LinkServer when more than one is
// connected, since LinkServer then refuses to start without --probe.
//
// The upload scripts pick it from the selected port's USB serial number,
// but that is not available here: Arduino IDE 2 asks arduino-cli for the
// debug configuration without passing the port at all (vscode-arduino-
// tools' buildDebugInfoArgs() sends only the FQBN, programmer and sketch),
// so {debug.port} never expands on that path. What is known is the chip,
// from the board's DEVICE string, and LinkServer lists the chip each probe
// is wired to. That tells an FRDM-MCXA153 from an FRDM-MCXN947, not two
// boards of the same kind; for those, this says so instead of leaving
// LinkServer's own error, whose advice (pass --probe) no IDE user can take.
//
// Not every on-board probe reports its chip: the FRDM-MCXA156 checked had
// none set ("MCU-LINK on-board", empty Device and Board columns), while the
// FRDM-MCXA153 and FRDM-MCXN947 ones do. So when no probe reports the chip
// but exactly one reports nothing at all, that one is taken -- every other
// probe names a different chip, so it is the only one that can be it.
//
// Returns "" when there is at most one probe, which LinkServer picks by
// itself.
func probeFor(linkserver, device string) (string, error) {
	probes := listProbes(linkserver)
	if len(probes) < 2 {
		return "", nil
	}

	chip := chipOf(device)
	var matches, unidentified []string
	for _, p := range probes {
		switch p.chip {
		case chip:
			matches = append(matches, p.serial)
		case "":
			unidentified = append(unidentified, p.serial)
		}
	}

	switch len(matches) {
	case 1:
		fmt.Fprintf(os.Stderr, "gdb-bridge: %d probes connected; using %s, the one on the %s\n", len(probes), matches[0], chip)
		return matches[0], nil
	case 0:
		switch len(unidentified) {
		case 1:
			fmt.Fprintf(os.Stderr, "gdb-bridge: %d probes connected; none reports an %s, so using %s, "+
				"the only one that does not say which chip it is on\n", len(probes), chip, unidentified[0])
			return unidentified[0], nil
		case 0:
			return "", fmt.Errorf("%d debug probes are connected, but none of them reports an %s on it. "+
				"Leave only the board to debug connected", len(probes), chip)
		default:
			return "", fmt.Errorf("%d debug probes are connected; none of them reports an %s on it, "+
				"and %d (probes %s) do not say which chip they are on, so the debugger cannot tell which one is meant. "+
				"Leave only the board to debug connected", len(probes), chip, len(unidentified), strings.Join(unidentified, ", "))
		}
	default:
		return "", fmt.Errorf("%d boards with an %s are connected (probes %s), and the debugger cannot tell "+
			"which one is meant: Arduino IDE does not pass it the selected port. Leave only the board to debug connected",
			len(matches), chip, strings.Join(matches, ", "))
	}
}

// chipOf is the chip part of a LinkServer DEVICE string
// ("MCXA153:FRDM-MCXA153" -> "MCXA153").
func chipOf(device string) string {
	if i := strings.Index(device, ":"); i >= 0 {
		return device[:i]
	}
	return device
}

type linkProbe struct {
	serial string
	chip   string
}

// listProbes runs `LinkServer probes` and reads each probe's serial number
// and the chip it reports from the table it prints. The table is fixed-
// width, so the columns are cut where the header's "Serial", "Device" and
// "Board" titles start. Output that isn't in that shape gives an empty list,
// which leaves the choice to LinkServer, as before this existed.
//
// LinkServer's output is taken from stdout and stderr together, since which
// one the table goes to wasn't consistent when checked, and rows are kept
// once per serial number in case it shows up on both.
func listProbes(linkserver string) []linkProbe {
	out, err := exec.Command(linkserver, "probes").CombinedOutput()
	if err != nil {
		return nil
	}

	serialCol, deviceCol, boardCol := -1, -1, -1
	seen := map[string]bool{}
	var probes []linkProbe
	for _, line := range strings.Split(string(out), "\n") {
		line = strings.TrimRight(line, "\r")
		s, d, b := strings.Index(line, "Serial"), strings.Index(line, "Device"), strings.Index(line, "Board")
		if s >= 0 && d > s && b > d {
			serialCol, deviceCol, boardCol = s, d, b
			continue
		}
		if serialCol < 0 || len(line) <= deviceCol || strings.HasPrefix(strings.TrimSpace(line), "---") {
			continue
		}
		serial := strings.TrimSpace(line[serialCol:deviceCol])
		chip := strings.TrimSpace(line[deviceCol:min(boardCol, len(line))])
		if serial == "" || seen[serial] {
			continue
		}
		seen[serial] = true
		probes = append(probes, linkProbe{serial, chip})
	}
	return probes
}

// watchForReady copies r's lines to echo (so they still surface in whatever
// debug console is watching our own output) and reports on the returned
// channel once a line containing "GDB server listening" is seen (LinkServer's
// own readiness message, confirmed against its real output), or false if r
// hit EOF first without ever seeing one.
func watchForReady(r io.Reader, echo io.Writer, marker string) <-chan bool {
	result := make(chan bool, 1)
	go func() {
		scanner := bufio.NewScanner(r)
		found := false
		for scanner.Scan() {
			line := scanner.Text()
			fmt.Fprintln(echo, line)
			if !found && strings.Contains(line, marker) {
				found = true
				result <- true
			}
		}
		if !found {
			result <- false
		}
		// Keep draining after readiness so LinkServer's later log lines
		// still reach echo instead of blocking on a full pipe buffer.
	}()
	return result
}

// findGdbPortArg looks for `-c` followed by an argument like "gdb_port 3333"
// (cortex-debug's exact format, verified against the actual bundled
// extension) among the tool-supplied args, and returns the port number.
func findGdbPortArg(args []string) (int, bool) {
	re := regexp.MustCompile(`^gdb_port\s+(\d+)$`)
	for i, a := range args {
		if a == "-c" && i+1 < len(args) {
			if m := re.FindStringSubmatch(args[i+1]); m != nil {
				port, err := strconv.Atoi(m[1])
				if err == nil {
					return port, true
				}
			}
		}
	}
	return 0, false
}

// announceAfter is how long gdb-bridge prepares in silence before it tells
// cortex-debug that it is listening, ready or not.
//
// cortex-debug gives up 10 seconds after starting us unless it has seen the
// line, and finding LinkServer, the probe and starting the gdbserver can
// take longer: every start of LinkServer takes seconds on some machines.
// Up to here nothing is said, so that an error found by then ends the
// session with its own message, as an error at launch.
//
// The port stays closed until the gdbserver is up: gdb, which connects as
// soon as cortex-debug sees the line, tries a closed port again for 15
// seconds. Opening the port and letting gdb wait for an answer doesn't work:
// it waits 2 seconds, then sends its first packet again, and the late
// answers no longer match (tried with the package's gdb, 14.2).
const announceAfter = 6 * time.Second

var announced sync.Once

// announce prints the line cortex-debug waits for, once. It matches its
// OpenOCDServerController.initMatch():
// /Info\s:[^\n]*Listening on port \d+ for gdb connection/i
func announce(ideGdbPort int) {
	announced.Do(func() {
		fmt.Printf("Info : Listening on port %d for gdb connections\n", ideGdbPort)
		os.Stdout.Sync()
	})
}

// announceInTime has the line printed after announceAfter if nothing has
// printed it by then. Without a port from cortex-debug it does nothing.
func announceInTime(toolArgs []string) {
	if idePort, ok := findGdbPortArg(toolArgs); ok {
		time.AfterFunc(announceAfter, func() { announce(idePort) })
	}
}

// runServerMode binds ideGdbPort (the port cortex-debug already decided on
// and told gdb about), announces readiness the way it's watching for, then
// relays every client connection to a fresh connection to LinkServer's
// gdbserver, for as long as this process lives.
func runServerMode(ideGdbPort int, lsPort int) {
	l, err := net.Listen("tcp", fmt.Sprintf("127.0.0.1:%d", ideGdbPort))
	if err != nil {
		fmt.Fprintln(os.Stderr, "gdb-bridge: could not bind port", ideGdbPort, "for the debug UI:", err)
		os.Exit(1)
	}
	defer l.Close()

	announce(ideGdbPort)

	for {
		client, err := l.Accept()
		if err != nil {
			return // listener closed, e.g. we're shutting down
		}
		go func() {
			defer client.Close()
			lsConn, err := net.DialTimeout("tcp", fmt.Sprintf("127.0.0.1:%d", lsPort), 5*time.Second)
			if err != nil {
				fmt.Fprintln(os.Stderr, "gdb-bridge: could not reach LinkServer's gdbserver:", err)
				return
			}
			defer lsConn.Close()
			relay(client, client, lsConn)
		}()
	}
}

// relay bridges in/out (what gdb reads from / writes to) with conn (the
// TCP connection to LinkServer's gdbserver) in both directions, until
// either side closes.
func relay(in io.Reader, out io.Writer, conn net.Conn) {
	done := make(chan struct{}, 2)
	go func() {
		io.Copy(conn, in)
		done <- struct{}{}
	}()
	go func() {
		io.Copy(out, conn)
		done <- struct{}{}
	}()
	<-done
}

func setupSignalCleanup(cmd *exec.Cmd) {
	if runtime.GOOS == "windows" {
		return // no POSIX signals to catch; best-effort only on Unix for now
	}
	sigs := make(chan os.Signal, 1)
	signal.Notify(sigs, syscall.SIGTERM, syscall.SIGINT)
	go func() {
		<-sigs
		killProcess(cmd)
		os.Exit(0)
	}()
}

func killProcess(cmd *exec.Cmd) {
	if cmd.Process != nil {
		cmd.Process.Kill()
	}
	cmd.Wait()
}

// reserveFreePort asks the OS for an unused TCP port by binding to port 0,
// then immediately releases it. There's an inherent (tiny, single-user,
// local-only) race between the release and LinkServer's own bind, but
// there's no portable way to hand Go's already-open listening socket
// directly to another process's --gdb-port flag, so this is the standard
// compromise.
func reserveFreePort() (int, net.Listener, error) {
	l, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		return 0, nil, err
	}
	return l.Addr().(*net.TCPAddr).Port, l, nil
}

// flashSizeBug lists LinkServer versions whose flash driver takes a
// chip's flash for smaller than it is, so loading a larger sketch fails
// ("Attempt to load into missing flash area"). findLinkServer passes over
// them while another install is present -- for every board, not just the
// affected chip: LinkServer leaves its redlinkserv running after a session,
// and 26.9 fails ("Redlink interface error 240") when the one it finds was
// started by 26.6, so all boards have to use the same version. Keep in
// step with the same list in tools/upload.sh and tools/upload.bat.
var flashSizeBug = []struct{ versionPrefix, chip string }{
	{"26.9.", "MCXA153"}, // reads its 128KB as 32KB; mended in 26.12.162
}

// findLinkServer mirrors the discovery logic in tools/upload.sh and
// tools/upload.bat, so this binary finds the same install regardless of
// which one a given user has.
func findLinkServer(device string) (string, error) {
	installs := linkServerInstalls()
	if len(installs) == 0 {
		return "", fmt.Errorf("not found")
	}
	return pickLinkServer(installs, device), nil
}

// linkServerInstalls lists the LinkServer executables found, the preferred
// one first: newest version first, and on Linux the fixed install path
// ahead of the versioned ones and PATH last.
func linkServerInstalls() []string {
	var installs []string
	switch runtime.GOOS {
	case "darwin":
		installs = versionedDirs("/Applications", "LinkServer", "LinkServer")
	case "linux":
		if fixed := "/usr/local/LinkServer/LinkServer"; isExecutable(fixed) {
			installs = append(installs, fixed)
		}
		installs = append(installs, versionedDirs("/usr/local", "LinkServer_", "LinkServer")...)
		if p, err := exec.LookPath("LinkServer"); err == nil {
			installs = append(installs, p)
		}
	case "windows":
		installs = versionedDirs(`C:\NXP`, "LinkServer", "LinkServer.exe")
	}
	return installs
}

// pickLinkServer returns the first of installs whose version is not in
// flashSizeBug, or the first of all when every one is -- other chips are
// unaffected, and a sketch that fits in what the bug leaves still loads.
// Only for the affected chip does that last case come with a warning.
func pickLinkServer(installs []string, device string) string {
	chip := chipOf(device)
	var skipped []string
	var skippedFor string
	for _, p := range installs {
		v := linkServerVersion(p)
		bugChip := ""
		for _, b := range flashSizeBug {
			if strings.HasPrefix(v, b.versionPrefix) {
				bugChip = b.chip
			}
		}
		if bugChip == "" {
			if len(skipped) > 0 {
				fmt.Fprintf(os.Stderr, "gdb-bridge: using LinkServer %s; %s reads the %s's flash as 32KB\n",
					v, strings.Join(skipped, ", "), skippedFor)
			}
			return p
		}
		skipped = append(skipped, v)
		skippedFor = bugChip
	}
	if skippedFor == chip {
		fmt.Fprintf(os.Stderr, "gdb-bridge: LinkServer %s reads the %s's flash as 32KB, so a sketch larger than that "+
			"will fail to load. Install LinkServer 26.12.162 or later, which mends this; it is then used automatically. Download: "+
			"https://github.com/teddokano/mcx-arduino-core#installing-linkserver\n",
			skipped[0], chip)
	}
	return installs[0]
}

var folderVersionRe = regexp.MustCompile(`^LinkServer_(\d+(?:\.\d+)+)$`)

// linkServerVersion is the version of a LinkServer executable: the one in
// the name of its folder, with symlinks resolved ("LinkServer_26.9.130" ->
// "26.9.130"), or else what it reports itself. Asking it takes a second or
// more each time.
func linkServerVersion(linkserver string) string {
	for _, p := range []string{linkserver, resolved(linkserver)} {
		if m := folderVersionRe.FindStringSubmatch(filepath.Base(filepath.Dir(p))); m != nil {
			return m[1]
		}
	}
	return reportedVersion(linkserver)
}

// resolved is path with its symlinks resolved, or path itself.
func resolved(path string) string {
	if r, err := filepath.EvalSymlinks(path); err == nil {
		return r
	}
	return path
}

var versionRe = regexp.MustCompile(`LinkServer v(\d+(?:\.\d+)+)`)

// reportedVersion is the version `LinkServer --version` reports
// ("LinkServer v26.9.130 [Build 130] ..." -> "26.9.130"), or "" if it
// can't be read.
func reportedVersion(linkserver string) string {
	out, err := exec.Command(linkserver, "--version").CombinedOutput()
	if err != nil {
		return ""
	}
	if m := versionRe.FindSubmatch(out); m != nil {
		return string(m[1])
	}
	return ""
}

// versionedDirs finds the entries directly under dir whose names start with
// prefix and returns the path to exeName inside each where that file exists
// and is executable, highest version first by version-aware comparison (so
// "LinkServer_9.0.0" doesn't win over "LinkServer_26.6.137" the way a plain
// lexicographic sort would).
func versionedDirs(dir, prefix, exeName string) []string {
	entries, err := os.ReadDir(dir)
	if err != nil {
		return nil
	}
	var candidates []string
	for _, e := range entries {
		if e.IsDir() && strings.HasPrefix(e.Name(), prefix) {
			candidates = append(candidates, e.Name())
		}
	}
	sort.Slice(candidates, func(i, j int) bool {
		return versionLess(candidates[j], candidates[i])
	})
	var paths []string
	for _, c := range candidates {
		if p := filepath.Join(dir, c, exeName); isExecutable(p) {
			paths = append(paths, p)
		}
	}
	return paths
}

var numRe = regexp.MustCompile(`\d+`)

// versionLess compares two strings by their embedded numeric runs (e.g.
// "LinkServer_26.6.137" -> [26, 6, 137]), falling back to a plain string
// comparison if either has none -- a lightweight stand-in for `sort -V`.
func versionLess(a, b string) bool {
	an, bn := numRe.FindAllString(a, -1), numRe.FindAllString(b, -1)
	if len(an) == 0 || len(bn) == 0 {
		return a < b
	}
	for i := 0; i < len(an) && i < len(bn); i++ {
		ai, _ := strconv.Atoi(an[i])
		bi, _ := strconv.Atoi(bn[i])
		if ai != bi {
			return ai < bi
		}
	}
	return len(an) < len(bn)
}

func isExecutable(path string) bool {
	fi, err := os.Stat(path)
	if err != nil || fi.IsDir() {
		return false
	}
	if runtime.GOOS == "windows" {
		return true // no exec bit on Windows; existence is enough
	}
	return fi.Mode()&0111 != 0
}
