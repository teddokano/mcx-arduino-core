#!/usr/bin/env python3
"""Draw the figures of TUTORIAL.md / TUTORIAL.ja.md into img/wiring/.

Usage: python3 generate_tutorial_figures.py

The boards are the breadboard views of the Fritzing parts (generate_fritzing_parts.py),
so a wire always ends on the pin its label names. Fritzing itself is not needed.
The words in the figures are English and pin names only: both languages use the same files.
Units are mm; a board's top-left corner is (0, 0).
"""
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


def knob(name, analog, pwm=None):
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
    if pwm:
        s += led_guide(-68, y0 - 29)
        top = y0 - 31
        bottom = b.cfg["h"] + 8 if right_side else y0 + 52
        save("analog_write_" + name, -75, top, 148 if right_side else 131, bottom - top, s)
    else:
        save("analog_read_" + name, -75, y0 - 4, 131, 56, s)


def buzzer():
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
    y = bb.y + 39
    s += text(cx - 6, y, 3, "Passive piezo buzzer")
    s += text(cx - 6, y + 4.4, 2.6, "either way round", BLACK, weight="normal")
    s += text(cx - 6, y + 8.2, 2.6, "(a leg marked +, if any: to D13)", BLACK, weight="normal")
    save("tone", 24, y0 - 6, 88, 56, s, 7)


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


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    usb()
    knob("A153", "A0")
    knob("N947", "A2")
    knob("A153", "A0", "PWM0")
    knob("N947", "A2", "PWM0")
    knob("C444", "A0", "D3")
    buzzer()
    sensor("N236")
    sensor("C444")
    a, n = Board("A153").pin["D1"][1], Board("N947").pin["MB_RX"][1]
    serial1("A153", "D1", "D0", (14, a - 24, 66, 38), 11, (("D1 (TX)", a - 1.2), ("D0 (RX)", a + 3.8)))
    serial1("N947", "MB_RX", "MB_TX", (0, n - 14, 76, 38), 13, (("MB_RX", n - 1.2), ("MB_TX", n + 3.8)))
    two_boards()
