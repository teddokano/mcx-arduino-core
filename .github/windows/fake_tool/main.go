// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT

// Stands in for probe-rs.exe and LinkServer.exe in test_upload_bat.py:
// writes down the arguments it was called with, and lists probes or fails
// as the environment says.
//
//	FAKE_LOG         file that gets one JSON line for each call
//	FAKE_PROBES      what "list" (probe-rs) and "probes" (LinkServer) print
//	FAKE_LIST_MISSES how many of the first listings leave the probes out
//	FAKE_FAILS       how many of the first writes fail
package main

import (
	"encoding/json"
	"fmt"
	"os"
	"strconv"
	"strings"
)

type call struct {
	Exe  string   `json:"exe"`
	Args []string `json:"args"`
}

func number(name string) int {
	n, _ := strconv.Atoi(os.Getenv(name))
	return n
}

func main() {
	args := os.Args[1:]
	verb := ""
	if len(args) > 0 {
		verb = args[0]
	}

	log := os.Getenv("FAKE_LOG")
	before := 0
	if old, err := os.ReadFile(log); err == nil {
		for _, line := range strings.Split(string(old), "\n") {
			var c call
			if json.Unmarshal([]byte(line), &c) == nil && len(c.Args) > 0 && c.Args[0] == verb {
				before++
			}
		}
	}
	line, _ := json.Marshal(call{os.Args[0], args})
	if f, err := os.OpenFile(log, os.O_APPEND|os.O_CREATE|os.O_WRONLY, 0o644); err == nil {
		f.Write(append(line, '\n'))
		f.Close()
	}

	switch verb {
	case "list", "probes":
		if before >= number("FAKE_LIST_MISSES") {
			fmt.Println(os.Getenv("FAKE_PROBES"))
		} else {
			fmt.Println("No debug probes were found.")
		}
	case "download", "flash":
		if before < number("FAKE_FAILS") {
			fmt.Fprintf(os.Stderr, "\x1b[1m\x1b[31mError\x1b[0m: made to fail, call %d\n", before+1)
			os.Exit(1)
		}
		fmt.Fprint(os.Stderr, "\x1b[2K\x1b[1mFinished\x1b[0m in 1.23s\r\n")
	}
}
