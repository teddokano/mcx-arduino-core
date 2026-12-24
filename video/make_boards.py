#!/usr/bin/env python3
"""Write boards.js: the drawings of the five boards, from the Fritzing parts, for index.html."""
import json
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fritzing"))
import generate_tutorial_figures as fig  # noqa: E402

# The small ones that light when the board is plugged in: the power LED (green), and MCU-Link's
# USB_ACTIVE (green, steady once the computer has found it) and ISP_EN (red, fades in and out).
# In mm, as fig.LED (the RGB LED), and from the same photos; A156 from figure 6 of its user manual (UM12121); N947 checked on a photo
# of a running board. N236: which of the row of three is which is assumed from D6, D7, D8.
SMALL = {"A153": [(2.7, 25.3), (35.5, 30.9), (33.6, 30.9)],
         "A156": [(19.5, 37.2), (43.2, 21.2), (43.2, 26.1)],
         "N947": [(9.1, 71.7), (42.2, 24.4), (26.5, 38.0)],
         "N236": [(11.5, 52.3), (37.4, 22.0), (37.4, 23.4)],
         "C444": [(4.8, 25.9), (37.6, 30.9), (35.8, 30.9)]}
out = {}
for name, led in fig.LED.items():
    b = fig.Board(name)
    out[name] = {"svg": b.svg, "w": fig.parts.BOARD_W, "h": b.cfg["h"], "led": led, "small": SMALL[name],
                 "usb": [x + w / 2 for x, w in b.cfg["usb"]],
                 "buttons": {n: (x, y) for x, y, n, _ in b.cfg["buttons"]}}
with open(os.path.join(HERE, "boards.js"), "w", encoding="utf-8") as fh:
    fh.write("const BOARDS = " + json.dumps(out) + ";\n")
print("wrote boards.js")
