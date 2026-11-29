# Generates the Fritzing part for the ZY-45 mini breadboard (45 holes): the
# .fzp, the two SVGs and the .fzpz. Dimensions are from the maker's drawing
# (see README.md).
import hashlib, os, sys, zipfile

OUT = sys.argv[1]
NAME = "ZY-45_Breadboard"
MODULE_ID = hashlib.md5(b"ZY-45 mini breadboard, mcx-arduino-core, v1").hexdigest()

P = 2.54                      # hole pitch, mm, both ways
W, H = 25.16, 20.0            # overall outline, mm
W_IN, H_IN = 19.16, 16.0      # the outline without the corner notches
NX, NY = (W - W_IN) / 2, (H - H_IN) / 2          # one notch: 3 x 2 mm

ROWS = "ABCDE"                                   # not printed on the part
COLS = ["L", "1", "2", "3", "4", "5", "6", "7", "R"]   # only 1-7 are printed
X0 = (W - (len(COLS) - 1) * P) / 2               # the grid is centred
Y0 = (H - (len(ROWS) - 1) * P) / 2

HOLES = [(f"{r}{c}", X0 + i * P, Y0 + j * P)
         for i, c in enumerate(COLS) for j, r in enumerate(ROWS)]

def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", newline="\n") as f:
        f.write(text)

# ---- the top view, for the breadboard view and the icon ----
def drawing(layer):
    s = ['<?xml version="1.0" encoding="UTF-8"?>',
         f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">',
         f'<g id="{layer}">']
    outline = [(NX, 0), (W - NX, 0), (W - NX, NY), (W, NY), (W, H - NY), (W - NX, H - NY),
               (W - NX, H), (NX, H), (NX, H - NY), (0, H - NY), (0, NY), (NX, NY)]
    pts = " ".join(f"{x:.3f},{y:.3f}" for x, y in outline)
    s.append(f'<polygon points="{pts}" fill="#efede2" stroke="#b9b6a8" stroke-width="0.2" stroke-linejoin="round"/>')
    # the grooves that set the two end groups apart
    for k in (0.5, 7.5):
        s.append(f'<rect x="{X0 + k * P - 0.27:.3f}" y="{H / 2 - 6.0:.3f}" width="0.54" height="12.0" rx="0.27" fill="#cbc8ba"/>')
    for name, x, y in HOLES:
        ident = f' id="{name}pin"' if layer != "icon" else ""
        s.append(f'<g{ident}><circle cx="{x:.3f}" cy="{y:.3f}" r="0.8" fill="#d3d0c3"/>'
                 f'<circle cx="{x:.3f}" cy="{y:.3f}" r="0.45" fill="#3a3a36"/></g>')
    # 1-7 along the bottom edge, under the seven middle groups
    for i in range(1, 8):
        s.append(f'<text x="{X0 + i * P:.3f}" y="{H - 0.9:.3f}" font-family="Droid Sans, sans-serif" '
                 f'font-size="2.8" fill="#8f8c7e" text-anchor="middle">{i}</text>')
    s += ['</g>', '</svg>', '']
    return "\n".join(s)

def fzp():
    # as in Fritzing's own Mini Breadboard: the schematic and PCB views use the
    # breadboard drawing, and the part counts as a breadboard by its properties
    c = []
    for name, _, _ in HOLES:
        p = f'<p layer="breadboardbreadboard" svgId="{name}pin"/>'
        c.append(f'''  <connector id="{name}" name="{name}" type="female">
   <description>breadboard socket</description>
   <views>
    <breadboardView>{p}</breadboardView>
    <schematicView>{p}</schematicView>
    <pcbView>{p}</pcbView>
   </views>
  </connector>''')
    buses = []
    for col in COLS:
        members = "".join(f'<nodeMember connectorId="{r}{col}"/>' for r in ROWS)
        buses.append(f'  <bus id="group{col}">{members}</bus>')
    layers = f'<layers image="breadboard/{NAME}_breadboard.svg"><layer layerId="breadboardbreadboard"/></layers>'
    return f'''<?xml version="1.0" encoding="UTF-8"?>
<module fritzingVersion="0.9.6" moduleId="{MODULE_ID}">
 <version>1</version>
 <author>mcx-arduino-core</author>
 <title>ZY-45 Mini Breadboard (45 holes)</title>
 <label>Breadboard</label>
 <date>2026-11-30</date>
 <tags>
  <tag>breadboard</tag>
  <tag>ZY-45</tag>
  <tag>Akizuki 113330</tag>
 </tags>
 <properties>
  <property name="family">Breadboard</property>
  <property name="size">ZY-45</property>
  <property name="color">white</property>
 </properties>
 <description>ZY-45 mini breadboard, white (Akizuki Denshi 113330): 45 holes on a 2.54 mm grid, in 9 groups of 5 joined holes. No power rails. 25.16 x 20 mm.</description>
 <views>
  <iconView><layers image="icon/{NAME}_icon.svg"><layer layerId="icon"/></layers></iconView>
  <breadboardView>{layers}</breadboardView>
  <schematicView>{layers}</schematicView>
  <pcbView>{layers}</pcbView>
 </views>
 <connectors ignoreTerminalPoints="true">
{chr(10).join(c)}
 </connectors>
 <buses>
{chr(10).join(buses)}
 </buses>
</module>
'''

# all in svg/, with no folder per view (see W5500_Lite/make_part.py)
files = {
    f"{NAME}.fzp": fzp(),
    f"svg/{NAME}_breadboard.svg": drawing("breadboardbreadboard"),
    f"svg/{NAME}_icon.svg": drawing("icon"),
}
for rel, text in files.items():
    write(os.path.join(OUT, rel), text)

# the .fzpz: a flat zip, the part as part.<name>.fzp and each svg as svg.<view>.<name>
with zipfile.ZipFile(os.path.join(OUT, f"{NAME}.fzpz"), "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr(f"part.{NAME}.fzp", files[f"{NAME}.fzp"])
    for view in ("breadboard", "icon"):
        z.writestr(f"svg.{view}.{NAME}_{view}.svg", files[f"svg/{NAME}_{view}.svg"])
print("written to", OUT)
