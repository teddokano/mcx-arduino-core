#!/usr/bin/env python3
"""Draw the figures of the tutorial and docs/more_sketches (both languages) into img/wiring/.

Usage: python3 generate_tutorial_figures.py

The boards are the breadboard views of the Fritzing parts (generate_fritzing_parts.py),
so a wire always ends on the pin its label names. Fritzing itself is not needed.
The words in the figures are English and pin names only: both languages use the same files.
Units are mm; a board's top-left corner is (0, 0).
"""
import json
import os
import re
import sys

sys.dont_write_bytecode = True
import generate_fritzing_parts as parts  # noqa: E402

OUT = os.path.join(parts.REPO, "img", "wiring")
P = parts.P
RED, BLACK, ORANGE, PURPLE, BLUE, GREEN = "#d62828", "#222222", "#d98200", "#8e44ad", "#1769aa", "#2e8b57"
FONT = 'font-family="Helvetica,Arial,sans-serif"'


def text(x, y, size, s, color=BLACK, anchor="middle", weight="bold"):
    return ('<text x="%.2f" y="%.2f" font-size="%s" %s font-weight="%s" fill="%s" text-anchor="%s">%s</text>'
            % (x, y, size, FONT, weight, color, anchor, s))


def line(d, color, width, extra=""):
    return ('<path d="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" stroke-linejoin="round"%s/>'
            % (d, color, width, extra))


def rect(x, y, w, h, fill, stroke="none", sw=0.3, rx=0):
    return ('<rect x="%.2f" y="%.2f" width="%.2f" height="%.2f" rx="%s" fill="%s" stroke="%s" stroke-width="%s"/>'
            % (x, y, w, h, rx, fill, stroke, sw))


def tag(x, y, s, color, size=2.8):
    """A pin name in a coloured box, centred on (x, y)."""
    w = len(s) * size * 0.68 + 2
    return rect(x - w / 2, y - size * 0.72, w, size * 1.44, color, "#fff", 0.3, 0.8) + text(x, y + size * 0.36, size, s, "#fff")


def wire(d, color):
    return line(d, "#ffffff", 1.9) + line(d, color, 1.2)


def curve(x0, y0, x1, y1, color, pull=12):
    s = 1 if x1 > x0 else -1
    return wire("M%.2f %.2f C%.2f %.2f %.2f %.2f %.2f %.2f"
                % (x0, y0, x0 + s * pull, y0, x1 - s * pull, y1, x1, y1), color)


class Board:
    def __init__(self, name):
        self.name, self.cfg = name, parts.BOARDS[name]
        pins = parts.build_pins(name, self.cfg)
        self.pin = {p["key"]: (p["x"], p["y"]) for p in pins}
        s = parts.breadboard(name, self.cfg, pins)
        s = s[s.index('<g id="breadboardbreadboard">'):s.rindex("</svg>")]
        self.svg = re.sub(r' id="[^"]*"', "", s)

    def at(self, x, y):
        return '<g transform="translate(%s %s)">%s</g>' % (x, y, self.svg)


class Breadboard:
    """Ten columns (0-4, gap, 5-9); the five holes on each side of a row are joined."""

    def __init__(self, x, y, rows):
        self.x, self.y, self.rows = x, y, rows

    def hole(self, col, row):
        return self.x + 4.5 + col * P + (P if col > 4 else 0), self.y + 3.5 + (row - 1) * P

    def svg(self):
        h = 7 + (self.rows - 1) * P
        s = rect(self.x, self.y, 34.4, h, "#e9e9e6", "#b5b5b0", 0.3, 1.5)
        s += rect(self.hole(4, 1)[0] + 1.5, self.y + 0.4, 2.1, h - 0.8, "#d3d3cf")
        for r in range(1, self.rows + 1):
            for side in (0, 5):  # the joined holes
                x, y = self.hole(side, r)
                s += line("M%.2f %.2f h%.2f" % (x, y, 4 * P), "#cfcfca", 0.5)
            for c in range(10):
                x, y = self.hole(c, r)
                s += rect(x - 0.45, y - 0.45, 0.9, 0.9, "#555")
        return s


# ---------------------------------------------------------------- components
def led_lying(bb, plus, minus):
    """An LED seen from the side, legs to the right: the long leg in row `plus`, the short one in row `minus`."""
    x1, yp = bb.hole(7, plus)
    x0, ym = bb.hole(6, minus)
    base = bb.hole(4, 1)[0] + 0.6
    mid = (yp + ym) / 2
    k = 1 if ym > yp else -1  # the side the cathode is on
    s = line("M%.2f %.2f H%.2f L%.2f %.2f H%.2f" % (base, mid - k * 1.27, base + 1.6, base + 3, yp, x1), "#8c8c8c", 0.7)
    s += line("M%.2f %.2f H%.2f L%.2f %.2f H%.2f" % (base, mid + k * 1.27, base + 1.6, base + 3, ym, x0), "#8c8c8c", 0.7)
    s += ('<path d="M%.2f %.2f h-5 a2.5 2.5 0 0 0 0 5 h5 z" fill="#e5383b" stroke="#9d1218" stroke-width="0.3"/>'
          % (base - 1.2, mid - 2.5))
    top, bottom = (mid - 3.3, mid + 2.5) if k == 1 else (mid - 2.5, mid + 3.3)  # the flange is flat on the cathode side
    s += rect(base - 1.2, top, 1.3, bottom - top, "#c62828", "#9d1218")
    s += polarity(base + 3.6, yp - k * 2.5, "+") + polarity(base + 3.6, ym + k * 2.5, "-")
    return s


def polarity(x, y, sign, r=1.7):
    c = RED if sign == "+" else BLACK
    s = '<circle cx="%.2f" cy="%.2f" r="%s" fill="%s" stroke="#fff" stroke-width="0.3"/>' % (x, y, r, c)
    s += line("M%.2f %.2f h%.2f" % (x - r * 0.55, y, r * 1.1), "#fff", r * 0.28)
    if sign == "+":
        s += line("M%.2f %.2f v%.2f" % (x, y - r * 0.55, r * 1.1), "#fff", r * 0.28)
    return s


def led_guide(x, y):
    """How to tell the legs of an LED apart; 55 x 28 mm from (x, y)."""
    s = rect(x, y, 54.5, 28, "#fff8e6", "#e0b84c", 0.4, 1.5)
    cx = x + 24.5
    s += line("M%.2f %.2f v14" % (cx - 1.8, y + 11.5), "#8c8c8c", 0.9)
    s += line("M%.2f %.2f v8.5" % (cx + 1.8, y + 11.5), "#8c8c8c", 0.9)
    s += ('<path d="M%.2f %.2f v-4.5 a3.6 3.6 0 0 1 7.2 0 v4.5 z" fill="#e5383b" stroke="#9d1218" stroke-width="0.3"/>'
          % (cx - 3.6, y + 10.3))
    s += rect(cx - 4.8, y + 10.1, 8.4, 1.8, "#c62828", "#9d1218")
    s += polarity(cx - 7.6, y + 20.4, "+", 2) + polarity(cx + 7.6, y + 17, "-", 2)
    s += text(cx - 11, y + 20, 2.7, "long leg", RED, "end") + text(cx - 11, y + 23.4, 2.4, "to the pin", RED, "end", "normal")
    s += text(cx + 11, y + 16.6, 2.7, "short leg", BLACK, "start") + text(cx + 11, y + 20, 2.4, "via 1k\u03a9 to GND", BLACK, "start", "normal")
    s += text(cx + 11, y + 9.4, 2.4, "flat side", BLACK, "start", "normal")
    s += line("M%.2f %.2f L%.2f %.2f" % (cx + 10.3, y + 8.9, cx + 4.3, y + 10.8), "#666", 0.35)
    s += text(x + 2, y + 4.6, 3, "LED", RED, "start")
    return s


def resistor(bb, col, r0, r1):
    x, y0 = bb.hole(col, r0)
    y1 = bb.hole(col, r1)[1]
    m = (y0 + y1) / 2
    s = line("M%.2f %.2f V%.2f" % (x, y0, y1), "#8c8c8c", 0.7) + rect(x - 1.3, m - 3, 2.6, 6, "#e3c9a0", "#a98d5f", 0.2, 0.9)
    for dy, c in ((-2.1, "#7b3f00"), (-1, "#111"), (0.1, "#d00000"), (1.7, "#c9a227")):  # 1k, 5%
        s += rect(x - 1.3, m + dy, 2.6, 0.6, c)
    return s


def pot(bb, first):
    """A potentiometer with its legs in the rows first, first + 2 and first + 4."""
    x = bb.hole(6, 1)[0]
    s = "".join(line("M%.2f %.2f h-5" % (x, bb.hole(6, first + i)[1]), "#8c8c8c", 0.8) for i in (0, 2, 4))
    y = bb.hole(6, first + 2)[1]
    s += rect(x - 17, y - 6.6, 13.2, 13.2, "#2d6cb5", "#1b4577", 0.3, 1.5)
    s += '<circle cx="%.2f" cy="%.2f" r="4.2" fill="#ddd" stroke="#888" stroke-width="0.3"/>' % (x - 10.4, y)
    return s + line("M%.2f %.2f v-3" % (x - 10.4, y), "#444", 0.9)


# ------------------------------------------------------------------- figures
def save(name, x, y, w, h, body, scale=6):
    svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="%s %s %s %s">\n%s\n</svg>\n'
           % (round(w * scale), round(h * scale), parts.f(x), parts.f(y), parts.f(w), parts.f(h),
              rect(x, y, w, h, "#ffffff") + body))
    with open(os.path.join(OUT, name + ".svg"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(svg)
    print("wrote", name + ".svg")


def usb():
    connectors = {"A153": ("J8", "J15"), "A156": ("J23", "J21"), "N947": ("J11", "J17"),
                  "N236": ("J11", "J10"), "C444": ("J12", "J13")}
    s = ""
    for i, (name, (mcu, link)) in enumerate(connectors.items()):
        b, x0, y0 = Board(name), 5 + i * 60, 43
        s += b.at(x0, y0) + text(x0 + parts.BOARD_W / 2, 7, 5.4, "FRDM-MCX" + name)
        xm, xl = (x0 + x + w / 2 for (x, w) in b.cfg["usb"])
        s += text(xm + 2, 16, 3.3, "MCU USB", "#777", "end") + text(xm, 22, 4.4, mcu, "#777")
        s += text(xl - 5, 16, 4, "MCU-Link", RED, "start") + text(xl, 22, 5.4, link, RED)
        s += rect(xl - 1.6, 24.5, 3.2, 8, "#333") + rect(xl - 4.6, 31.5, 9.2, 9.5, "#333", rx=1.5)
        s += '<circle cx="%.2f" cy="44" r="8" fill="none" stroke="%s" stroke-width="1.4"/>' % (xl, RED)
    save("usb_connectors", 0, 0, 303, 159, s, 4)


# The RGB LED, in mm from the top left corner with the USB connectors at the top. Measured on the
# photos of the boards in Zephyr's documentation, scaled by the known places of the buttons.
LED = {"A153": (17.4, 85.9), "A156": (42.6, 80.4), "N947": (41.1, 66.3), "N236": (8.9, 92.1), "C444": (19.9, 42.7)}


def led_and_buttons():
    """Where the LED that a sketch controls is, and the buttons SW1 (RESET) and SW2."""
    s = ""
    for i, (name, (lx, ly)) in enumerate(LED.items()):
        b, x0, y0 = Board(name), 5 + i * 60, 15
        s += b.at(x0, y0) + text(x0 + parts.BOARD_W / 2, 7, 5.4, "FRDM-MCX" + name)
        s += rect(x0 + lx - 1.4, y0 + ly - 1.4, 2.8, 2.8, "#f4f4ee", "#999", 0.2, 0.3)
        s += '<circle cx="%.2f" cy="%.2f" r="3.4" fill="none" stroke="#35d05c" stroke-width="1.2"/>' % (x0 + lx, y0 + ly)
        beside = name == "A156"  # SW2 is right next to it
        s += tag(x0 + lx - (9.5 if beside else 0), y0 + ly - (0 if beside else 7), "LED", "#1f9d45", 4)
        for x, y, n, _ in b.cfg["buttons"]:
            if n == "SW3":
                continue
            c, word = (("#5b6670", "RESET") if n == "SW1" else (BLUE, "SW2"))
            s += '<circle cx="%.2f" cy="%.2f" r="3.3" fill="none" stroke="%s" stroke-width="1.2"/>' % (x0 + x, y0 + y, "#aab4bd" if n == "SW1" else "#4aa3ff")
            w = len(word) * 4 * 0.68 + 2
            tx = min(max(x0 + x, x0 + w / 2 - 1), x0 + parts.BOARD_W - w / 2 + 1)
            s += tag(tx, y0 + y + 7.4 if n == "SW1" else y0 + y - 7, word, c, 4)
    save("led_and_buttons", 0, 0, 303, 131, s, 4)


def knob(name, analog, pwm=None, drawing_only=False):
    """2.6 (the potentiometer alone) and 2.7 (with an LED on `pwm`)."""
    b = Board(name)
    y0 = b.cfg["y0"]
    right_side = pwm is not None and pwm.startswith("D")  # the LED's pin is on the far side of the board
    bb = Breadboard(-60, y0 + 2, 17 if pwm else 9)
    s = b.at(0, 0) + bb.svg()
    first = 3 if not pwm or right_side else 11
    s += pot(bb, first)

    def to(row, key, color):
        x, y = bb.hole(9, row)
        px, py = b.pin[key]
        return curve(x, y, px, py, color)

    label_x = -61.5
    s += text(label_x, bb.hole(0, first + 2)[1] + 1, 3, "10k\u03a9", anchor="end")
    s += to(first + 4, "GND#1" if not right_side else "GND#0", BLACK) + to(first, "3V3", RED)
    if pwm:
        plus, minus = (15, 13) if right_side else (3, 5)
        far = 9
        if right_side:
            s += to(far, "GND#1", BLACK)
        else:
            s += to(far, "GND#0", BLACK)
        s += resistor(bb, 7, minus, far) + led_lying(bb, plus, minus)
        s += text(label_x, bb.hole(0, plus)[1] + (-1.5 if right_side else 3.5), 3, "LED", anchor="end")
        s += text(label_x, bb.hole(0, far)[1] + (3.5 if right_side else -1.5), 3, "1k\u03a9", anchor="end")
        x, y = bb.hole(9, plus)
        px, py = b.pin[pwm]
        if right_side:
            low, r = b.cfg["h"] + 5, 4
            s += wire("M%.2f %.2f h12 q%d 0 %d %d V%.2f q0 %d %d %d H%.2f q%d 0 %d -%d V%.2f q0 -%d -%d -%d H%.2f"
                      % (x, y, r, r, r, low - r, r, r, r, 58, r, r, r, py + r, r, r, r, px), PURPLE)
            s += tag(66, py + 12, pwm, PURPLE)
        else:
            s += curve(x, y, px, py, PURPLE) + tag(-14, (y + py) / 2 - 3.4, pwm, PURPLE)
    s += to(first + 2, analog, ORANGE)
    s += tag(-7, b.pin[analog][1] + 3.6, analog, ORANGE)
    y3 = b.pin["3V3"][1]
    s += tag(-6.5, y3 - (1.6 if pwm and not right_side else 3.2), "3V3", RED, 2.4)
    s += tag(-6.5, b.pin["GND#0"][1] + 1.2, "GND", BLACK, 2.4)
    if drawing_only:
        return s
    if pwm:
        s += led_guide(-68, y0 - 29)
        top = y0 - 31
        bottom = b.cfg["h"] + 8 if right_side else y0 + 52
        save("analog_write_" + name, -75, top, 148 if right_side else 131, bottom - top, s)
    else:
        save("analog_read_" + name, -75, y0 - 4, 131, 56, s)


def buzzer(drawing_only=False):
    b = Board("A153")
    y0 = b.cfg["y0"]
    bb = Breadboard(74, y0 - 2, 11)
    s = b.at(0, 0) + bb.svg()
    gnd, sig = 3, 7
    x = bb.hole(3, 1)[0]
    cy = bb.hole(0, 5)[1]
    cx = bb.hole(7, 1)[0]
    for r in (gnd, sig):
        y = bb.hole(0, r)[1]
        s += line("M%.2f %.2f H%.2f" % (x, y, cx), "#8c8c8c", 0.8)
    s += '<circle cx="%.2f" cy="%.2f" r="7.6" fill="#2b2b2b" stroke="#000" stroke-width="0.3"/>' % (cx, cy)
    s += '<circle cx="%.2f" cy="%.2f" r="1.3" fill="#777"/>' % (cx, cy)
    for r, key, c in ((gnd, "GND#2", BLACK), (sig, "D13", GREEN)):
        hx, hy = bb.hole(0, r)
        px, py = b.pin[key]
        s += curve(px, py, hx, hy, c, 9)
    s += tag(61, b.pin["GND#2"][1] - 4, "GND", BLACK) + tag(61, b.pin["D13"][1] + 3.6, "D13", GREEN)
    if drawing_only:
        return s
    y = bb.y + 39
    s += text(cx - 6, y, 3, "Passive piezo buzzer")
    s += text(cx - 6, y + 4.4, 2.6, "either way round", BLACK, weight="normal")
    s += text(cx - 6, y + 8.2, 2.6, "(a leg marked +, if any: to D13)", BLACK, weight="normal")
    save("tone", 24, y0 - 6, 88, 56, s, 7)


def bench():
    """The potentiometer, the LED and the buzzer on one FRDM-MCXA153, for docs/play/ and the videos.

    They light, turn and press the parts themselves, at the places in BENCH_AT (mm).
    """
    b = Board("A153")
    board = b.at(0, 0)
    left, right = (f(drawing_only=True) for f in (lambda **k: knob("A153", "A0", "PWM0", **k), buzzer))
    pointer = re.compile(r'<path d="M(\S+) (\S+) v-3" fill="none" stroke="#444"[^>]*/>')
    m = pointer.search(left)
    left = pointer.sub("", left)  # drawn by the page, turned
    read = knob("A153", "A0", drawing_only=True)  # the potentiometer alone
    n = pointer.search(read)
    read = pointer.sub("", read).replace(board, "")
    temp = (21.7, 75.2)  # the P1755 (U8), from the photo in img/pins-FRDM-MCXA153-ard.png
    chip = rect(temp[0] - 1.6, temp[1] - 1.3, 3.2, 2.6, "#2f2f33", "#888", 0.15, 0.2)
    lx, ly = LED["A153"]
    rgb = rect(lx - 1.4, ly - 1.4, 2.8, 2.8, "#f4f4ee", "#999", 0.2, 0.3)
    bb = Breadboard(-60, b.cfg["y0"] + 2, 17)
    at = {"knob": [float(m.group(1)), float(m.group(2))], "rgb": [lx, ly], "temp": temp,
          "led": [bb.hole(4, 1)[0] - 3, (bb.hole(0, 3)[1] + bb.hole(0, 5)[1]) / 2],
          "buzzer": [Breadboard(74, 0, 11).hole(7, 1)[0], Breadboard(74, b.cfg["y0"] - 2, 11).hole(0, 5)[1]],
          "pins": b.pin, "w": parts.BOARD_W, "h": b.cfg["h"]}
    at["knobAlone"] = [float(n.group(1)), float(n.group(2))]
    at.update({n: [x, y] for x, y, n, _ in b.cfg["buttons"]})
    svg = board + chip + rgb + '<g class="left">%s</g><g class="right">%s</g>' % (left.replace(board, ""), right.replace(board, ""))
    path = os.path.join(parts.REPO, "docs", "play", "bench.js")
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("// Copyright (c) 2026 Tedd OKANO\n// SPDX-License-Identifier: MIT\n"
                 "// Made by fritzing/generate_tutorial_figures.py: the drawing, in mm, and where its parts are.\n"
                 "const BENCH = %s;\nconst KNOB_ALONE = %s;\nconst BENCH_AT = %s;\n" % (json.dumps(svg), json.dumps(read), json.dumps(at)))
    print("wrote docs/play/bench.js")


def mark(x, y, ok, r=4):
    """A tick or a cross in a disc."""
    s = '<circle cx="%.2f" cy="%.2f" r="%s" fill="%s"/>' % (x, y, r, "#1f9d45" if ok else RED)
    d = "M%.2f %.2f l%.2f %.2f l%.2f %.2f" % (x - r * 0.5, y + r * 0.05, r * 0.35, r * 0.4, r * 0.65, -r * 0.85) if ok else \
        "M%.2f %.2f l%.2f %.2f m0 %.2f l%.2f %.2f" % (x - r * 0.4, y - r * 0.4, r * 0.8, r * 0.8, -r * 0.8, -r * 0.8, r * 0.8)
    return s + line(d, "#fff", r * 0.25)


def breadboard_basics():
    """Which holes of a breadboard are joined, and what that means for a part."""
    s = ""
    bb = Breadboard(6, 16, 11)  # 1: the holes that are joined
    s += text(6, 9, 4, "1. Joined inside", anchor="start") + bb.svg()
    for side, row, c in ((0, 3, GREEN), (5, 3, ORANGE), (0, 7, PURPLE)):
        x, y = bb.hole(side, row)
        s += rect(x - 1.4, y - 1.3, 4 * P + 2.8, 2.6, "none", c, 0.7, 1.3) + line("M%.2f %.2f h%.2f" % (x, y, 4 * P), c, 0.7)
    x = bb.hole(5, 1)[0]
    s += text(23.2, 52, 3, "5 holes in a row are one wire.", weight="normal")
    s += text(23.2, 56, 3, "The groove in the middle cuts it.", weight="normal")
    for i, (ok, title) in enumerate(((True, "2. Across rows"), (False, "3. Along one row"))):
        x0 = 56 + i * 46
        b = Breadboard(x0, 16, 11)
        s += text(x0, 9, 4, title, anchor="start") + b.svg()
        if ok:
            s += resistor(b, 7, 3, 8)
        else:
            (xa, y), xb = b.hole(5, 5), b.hole(9, 5)[0]
            m = (xa + xb) / 2
            s += line("M%.2f %.2f H%.2f" % (xa, y, xb), "#8c8c8c", 0.7) + rect(m - 3, y - 1.3, 6, 2.6, "#e3c9a0", "#a98d5f", 0.2, 0.9)
            for dx, c in ((-2.1, "#7b3f00"), (-1, "#111"), (0.1, "#d00000"), (1.7, "#c9a227")):
                s += rect(m + dx, y - 1.3, 0.6, 2.6, c)
        s += mark(b.hole(2, 1)[0], b.hole(0, 6)[1] if ok else b.hole(0, 5)[1], ok)
        s += text(x0 + 17.2, 52, 3, "The current goes through it." if ok else "Both ends are on the same wire:", weight="normal")
        if not ok:
            s += text(x0 + 17.2, 56, 3, "the part does nothing.", weight="normal")
    x0 = 150  # 4: the rails of a larger one
    b = Breadboard(x0 + 11, 16, 11)
    s += text(x0, 9, 4, "4. Rails, on larger ones", anchor="start") + rect(x0, 16, 11, 7 + 10 * P, "#e9e9e6", "#b5b5b0", 0.3, 1.5) + b.svg()
    for dx, c, sign in ((3.4, RED, "+"), (7.4, "#1769aa", "-")):
        top, bottom = b.hole(0, 1)[1], b.hole(0, 11)[1]
        s += line("M%.2f %.2f V%.2f" % (x0 + dx, top, bottom), c, 0.7)
        for r in range(1, 12):
            s += rect(x0 + dx - 0.45, b.hole(0, r)[1] - 0.45, 0.9, 0.9, "#555")
    s += text(x0 + 3.4, 15, 3.4, "+", RED) + text(x0 + 7.4, 15, 3.4, "\u2212", "#1769aa")
    s += text(x0 + 22, 52, 3, "Joined from top to bottom:", weight="normal") + text(x0 + 22, 56, 3, "for 3V3 and GND.", weight="normal")
    save("breadboard_basics", 0, 0, 200, 61, s, 5)


def first_led():
    """An LED and a 1k resistor between D2 and GND, the same on every board."""
    b = Board("A153")
    g, d = b.pin["GND#2"], b.pin["D2"]
    bb = Breadboard(76, g[1] + 6, 11)
    s = b.at(0, 0) + bb.svg()
    parts_ = resistor(bb, 7, 3, 7) + led_lying(bb, 9, 7)
    s += '<g transform="translate(%.2f 0) scale(-1 1)">%s</g>' % (2 * bb.x + 34.4, parts_)
    for (px, py), row, c in ((g, 3, BLACK), (d, 9, PURPLE)):
        s += curve(px, py, *bb.hole(0, row), c, 9)
    s += tag(62, g[1] - 4, "GND", BLACK) + tag(62, d[1] + 4.4, "D2", PURPLE)
    s += text(bb.x + 36, bb.hole(0, 5)[1] + 1, 3, "1k\u03a9", anchor="start") + text(bb.x + 36, bb.hole(0, 8)[1] + 1, 3, "LED", anchor="start")
    s += led_guide(66, bb.y + 38)
    save("first_led", -3, b.cfg["y0"] - 8, 127, b.cfg["h"] - b.cfg["y0"] + 28, s)


def sensor(name):
    b = Board(name)
    y0 = b.cfg["y0"]
    s = b.at(0, 0)
    mx, my = 84, y0 - 1
    s += rect(mx, my, 26, 27, "#1f7a4d", "#0f5132", 0.3, 1.2)
    s += rect(mx + 13, my + 9, 6, 6, "#222", "#000") + text(mx + 13, my + 25, 2.8, "P3T1755", "#fff")
    rows = [("SCL", "D19", ORANGE), ("SDA", "D18", BLUE), ("GND", "GND#2", BLACK), ("VCC", "3V3", RED)]
    for i, (sig, key, c) in enumerate(rows):
        x, y = mx + 2.5, my + 3.5 + i * 5.4
        px, py = b.pin[key]
        if key == "3V3":  # crosses the board through the gap between the two right-hand sockets
            lane = y0 + 24.8
            s += wire("M%.2f %.2f C%.2f %.2f %.2f %.2f %.2f %.2f H%.2f C%.2f %.2f %.2f %.2f %.2f %.2f"
                      % (px, py, px + 9, py, px + 6, lane, px + 17, lane, 60, 74, lane, 72, y, x, y), c)
        else:
            s += curve(px, py, x, y, c, 13)
        s += '<circle cx="%.2f" cy="%.2f" r="1.1" fill="#d4a017"/>' % (x, y) + text(x + 2.2, y + 0.9, 2.6, sig, "#fff", "start")
        if key == "3V3":
            s += tag(-6, py, "3V3", c) + tag(64, lane + 3.8, "3V3", c)
        else:
            s += tag(62, {"D19": py - 2.6, "D18": py + 0.9, "GND#2": py + 1.4}[key], key.split("#")[0], c, 2.4)
    s += text(mx + 13, my + 31.5, 2.6, "Match the names: the order", weight="normal")
    s += text(mx + 13, my + 35.1, 2.6, "differs from module to module", weight="normal")
    save("i2c_sensor_" + name, -13, y0 - 7, 134, 58, s)


def serial1(name, tx, rx, view, loop, labels):
    b = Board(name)
    (x0, y0), (x1, y1) = b.pin[tx], b.pin[rx]
    s = b.at(0, 0)
    s += wire("M%.2f %.2f C%.2f %.2f %.2f %.2f %.2f %.2f" % (x0, y0, x0 + loop, y0 - (y1 - y0) * 2, x1 + loop, y1 + (y1 - y0) * 2, x1, y1), GREEN)
    lx = x0 + loop * 0.75 + 1.4 + max(len(n) for n, _ in labels) * 0.95 + 1
    for (n, y) in labels:
        s += tag(lx, y, n, GREEN)
    save("serial1_" + name, *view, s, 8)


def two_boards():
    b = Board("A153")
    y0, dx = b.cfg["y0"], 82
    s = b.at(0, 0) + b.at(dx, 0)
    for key, c, n in (("D19", ORANGE, "D19"), ("D18", BLUE, "D18"), ("GND#2", BLACK, "GND")):
        x, y = b.pin[key]
        s += wire("M%.2f %.2f H%.2f" % (x, y, x + dx), c)
    for x in (62, dx + 62):
        for key, c, n, d in (("D19", ORANGE, "D19 SCL", -3.4), ("D18", BLUE, "D18 SDA", 1.2), ("GND#2", BLACK, "GND", 1.6)):
            s += tag(x + 5, b.pin[key][1] + d, n, c, 2.6)
    s += text(26.7, 94.5, 3.6, "Board 1: controller") + text(dx + 26.7, 94.5, 3.6, "Board 2: target")
    save("i2c_two_boards", -3, -4, 160, 102, s)


# The IDE's window, in pixels
def badge(x, y, n):
    return ('<circle cx="%d" cy="%d" r="17" fill="%s" stroke="#fff" stroke-width="3"/>' % (x, y, RED)
            + text(x, y + 7.5, 21, str(n), "#fff"))


def code(x, y, t, size=15, color="#444"):
    return ('<text x="%d" y="%d" font-size="%d" font-family="Menlo,Consolas,monospace" fill="%s" xml:space="preserve">%s</text>'
            % (x, y, size, color, t))


def frame(x, y, w, h):
    return rect(x, y, w, h, "none", RED, 4, 8)


def ide_toolbar(board="FRDM-MCXA153"):
    s = rect(20, 20, 860, 560, "#fff", "#9aa5a6", 2, 12)
    s += '<path d="M20 86 V32 a12 12 0 0 1 12 -12 H868 a12 12 0 0 1 12 12 V86 z" fill="#00878f"/>'
    for x in (56, 104):
        s += '<circle cx="%d" cy="53" r="18" fill="#7fcbcd"/>' % x
    s += line("M48 53 l6 6 l11 -12", "#004f54", 3) + line("M95 53 h17 m-7 -7 l7 7 l-7 7", "#004f54", 3)
    s += rect(140, 36, 300, 34, "#fff", rx=3) + text(156, 58, 16, board, "#444", "start")
    s += line("M418 50 l6 6 l6 -6", "#444", 2.5)
    s += line("M748 54 h6 l5 -11 l7 21 l5 -10 h6", "#fff", 2.5)  # the Serial Plotter
    s += '<circle cx="836" cy="51" r="9" fill="none" stroke="#fff" stroke-width="3"/><circle cx="836" cy="51" r="2.5" fill="#fff"/>'
    s += line("M829 58 l-6 7", "#fff", 3)
    for x in (820, 852, 859):
        s += '<circle cx="%d" cy="51" r="1.8" fill="#fff"/>' % x
    return s


def ide_window(first, lines, split, top=122):
    """The toolbar, the sketch's `lines` numbered from `first`, and an empty panel from y = `split` down."""
    s = ide_toolbar()
    for i, t in enumerate(lines):
        t = t.replace('"', "&quot;")
        s += code(50, top + i * 25, str(i + first), color="#8aa") + code(84, top + i * 25, t)
    return s + rect(21, split, 858, 40, "#ecf1f1") + line("M21 %d H879" % split, "#c5cfd0", 2)


def install():
    """The tutorial's step 1: the Boards Manager. It shows no version number, so that it stays right after a release."""
    s = ide_toolbar("Select Board") + '<path d="M21 86 H83 V579 H32 a11 11 0 0 1 -11 -11 z" fill="#ecf1f1"/>' + rect(83, 86, 397, 493, "#f7f9f9")
    s += line("M83 86 V579 M480 86 V579", "#c5cfd0", 1.5)
    s += line("M39 109 h9 l4 5 h13 v17 h-26 z", "#7f8c8d", 2.5)                                    # the sketchbook
    s += line("M41 160 h24 v24 h-24 z M41 167 h-6 M41 177 h-6 M48 184 v5 M58 184 v5", "#00878f", 3)  # the boards
    s += rect(49, 168, 8, 8, "none", "#00878f", 2)
    s += line("M40 250 v24 M47 250 v24 M54 252 l8 22", "#7f8c8d", 3)                                # the libraries
    s += text(104, 114, 15, "BOARDS MANAGER", "#444", "start", "normal")
    s += rect(104, 126, 354, 36, "#fff", "#00979d", 2) + text(118, 150, 18, "nxp mcx", "#222", "start", "normal")
    for y, title, by, a, b in ((180, "Zephyr Community Boards", "by Arduino", "NXP FRDM MCXN947, NXP FRDM", "RW612, Renesas RA8D1 EK"),
                               (378, "NXP FRDM MCX Series", "by Tedd OKANO", "FRDM-MCXA153 (mcx-arduino-core),", "FRDM-MCXN947 (mcx-arduino-core)...")):
        s += line("M84 %d H480" % y, "#c5cfd0", 1.5) + text(104, y + 32, 19, title, "#33474a", "start") + text(104, y + 56, 16, by, "#556", "start", "normal")
        for i, t in enumerate(("Boards included in this package:", a, b)):
            s += text(104, y + 82 + i * 20, 14.5, t, "#667", "start", "normal")
        s += rect(104, y + 140, 92, 36, "#fff", "#b9c5c5", 1.5)
        s += "".join('<circle cx="%d" cy="%d" r="4" fill="#667"/>' % (122 + i * 15, y + 158) for i in range(3)) + line("M176 %d l5 5 l5 -5" % (y + 155), "#667", 2)
        s += rect(208, y + 140, 118, 36, "#00878f", rx=18) + text(267, y + 163.5, 15, "INSTALL", "#fff")
    s += frame(29, 150, 46, 46) + badge(52, 214, 1)
    s += frame(98, 120, 366, 48) + badge(492, 144, 2) + text(518, 151, 19, "Type nxp mcx", RED, "start")
    s += frame(94, 384, 376, 184) + badge(492, 440, 3) + text(518, 447, 19, "This one, by Tedd OKANO", RED, "start")
    s += line("M150 555 V561 H500", "#00878f", 2) + text(508, 543, 16, "The version: leave it as it is,", "#00737a", "start")
    s += text(508, 565, 16, "the latest one is already chosen", "#00737a", "start")
    save("install", 0, 0, 900, 600, s, 1)


def menu(x, y, w, rows, hot=None):
    s = rect(x + 3, y + 4, w, len(rows) * 30 + 12, "#d5dcdc", rx=4) + rect(x, y, w, len(rows) * 30 + 12, "#fff", "#9aa5a6", 1.5, 4)
    for i, (t, sub) in enumerate(rows):
        ry = y + 6 + i * 30
        if i == hot:
            s += rect(x + 2, ry, w - 4, 30, "#1b73d1")
        c = "#fff" if i == hot else "#333"
        s += text(x + 14, ry + 21, 16, t, c, "start", "normal")
        if sub:
            s += line("M%d %d l5 5 l-5 5" % (x + w - 18, ry + 10), c, 2)
    return s


def board_and_port():
    """The tutorial's step 2: the two choices in the Tools menu."""
    s = ""
    for y, n, hot, title in ((8, 1, 1, "The board"), (278, 2, 2, "The port")):
        s += rect(20, y, 960, 42, "#ecf1f1", rx=6)
        for x, t in ((40, "File"), (92, "Edit"), (146, "Sketch"), (290, "Help")):
            s += text(x, y + 27, 16, t, "#666", "start", "normal")
        s += rect(214, y + 5, 62, 32, "#cfe6e7", rx=4) + text(245, y + 27, 16, "Tools", "#222")
        s += menu(214, y + 42, 200, [("Serial Monitor", 0), ("Board", 1), ("Port", 1)], hot)
        s += badge(178, y + 63 + hot * 30, n) + text(150, y + 70 + hot * 30, 19, title, RED, "end")
    y = 50 + 36
    s += menu(414, y, 236, [("Boards Manager...", 0), ("Arduino AVR Boards", 1), ("NXP FRDM MCX Series", 1)], 2)
    names = ("A153", "N947", "A156", "N236", "C444")
    s += menu(650, y + 30, 320, [("FRDM-MCX%s (mcx-arduino-core)" % n, 0) for n in names], 0)
    s += frame(646, y + 26, 328, 170)
    s += text(640, y + 150, 17, "Choose yours", RED, "end")
    y = 320 + 66
    s += menu(414, y, 400, [("COM3 (FRDM-MCXA153 (mcx-arduino-core))", 0)], 0)
    s += frame(410, y - 4, 408, 50)
    s += text(414, y + 74, 16, "macOS: /dev/cu.usbmodem...    Windows: COM3    Linux: /dev/ttyACM0", "#444", "start", "normal")
    save("board_and_port", 0, 0, 1000, 480, s, 1)


def upload():
    """The tutorial's step 3: where to click, and how to tell that it is done."""
    s = ide_window(1, ("void setup() {", "  pinMode(LED_BUILTIN, OUTPUT);", "}", "", "void loop() {",
                       "  digitalWrite(LED_BUILTIN, LOW);   // on", "  delay(500);",
                       "  digitalWrite(LED_BUILTIN, HIGH);  // off", "  delay(500);", "}"), 405, 156)
    s += text(46, 433, 16, "Output", "#222", "start") + line("M46 442 h54", "#00878f", 3)
    s += rect(600, 506, 256, 50, "#fff", "#9aa5a6", 1.5, 4)
    s += '<circle cx="626" cy="531" r="10" fill="#00878f"/>' + text(626, 537, 15, "i", "#fff")
    s += text(648, 537, 17, "Done uploading.", "#222", "start", "normal")
    s += frame(80, 29, 48, 48) + badge(104, 104, 1) + text(130, 111, 19, "Click here", RED, "start")
    s += frame(592, 498, 272, 66) + badge(562, 531, 2) + text(536, 538, 19, "Wait for this", RED, "end")
    save("upload", 0, 0, 900, 600, s, 1)


def serial_monitor():
    """The tutorial's step 4: where to click, and where the text comes out."""
    s = ide_window(7, ("void loop() {", '  Serial.print("Hello! ");', "  Serial.println(count);", "  count++;",
                       "  delay(1000);", "}"), 285)
    s += rect(21, 320, 858, 55, "#ecf1f1")
    s += text(46, 313, 16, "Output", "#667", "start", "normal") + text(124, 313, 16, "Serial Monitor", "#222", "start")
    s += line("M124 322 h118", "#00878f", 3)
    s += rect(40, 332, 500, 34, "#fff", "#c5cfd0", 1.5) + text(52, 354, 14, "Message (Enter to send message to ...)", "#999", "start", "normal")
    s += rect(552, 332, 130, 34, "#fff", "#c5cfd0", 1.5) + text(564, 355, 15, "New Line", "#444", "start", "normal")
    s += rect(694, 332, 166, 34, "#fff", "#c5cfd0", 1.5) + text(706, 355, 15, "115200 baud", "#222", "start")
    s += line("M664 346 l5 5 l5 -5 M840 346 l5 5 l5 -5", "#444", 2)
    for i in range(6):
        s += code(46, 408 + i * 27, "Hello! %d" % i, 18, "#222")
    s += frame(808, 28, 62, 48) + badge(800, 100, 1) + text(776, 107, 19, "Click here", RED, "end")
    s += frame(688, 326, 178, 46) + badge(710, 400, 2) + text(736, 407, 19, "115200", RED, "start")
    s += frame(34, 384, 160, 180) + badge(222, 474, 3) + text(248, 481, 19, "The text from the board", RED, "start")
    save("serial_monitor", 0, 0, 900, 600, s, 1)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    usb()
    install()
    board_and_port()
    led_and_buttons()
    upload()
    serial_monitor()
    knob("A153", "A0")
    knob("N947", "A2")
    knob("A153", "A0", "PWM0")
    knob("N947", "A2", "PWM0")
    knob("C444", "A0", "D3")
    buzzer()
    breadboard_basics()
    first_led()
    sensor("N236")
    sensor("C444")
    a, n = Board("A153").pin["D1"][1], Board("N947").pin["MB_RX"][1]
    serial1("A153", "D1", "D0", (14, a - 24, 66, 38), 11, (("D1 (TX)", a - 1.2), ("D0 (RX)", a + 3.8)))
    serial1("N947", "MB_RX", "MB_TX", (0, n - 14, 76, 38), 13, (("MB_RX", n - 1.2), ("MB_TX", n + 3.8)))
    two_boards()
    bench()
