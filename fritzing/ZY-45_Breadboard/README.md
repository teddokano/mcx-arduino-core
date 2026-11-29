# ZY-45 mini breadboard: a Fritzing part

A part for [Fritzing](https://fritzing.org/) of the ZY-45 mini breadboard with
45 holes, white version, sold by Akizuki Denshi as
[113330](https://akizukidenshi.com/catalog/g/g113330).

To use it, open `ZY-45_Breadboard.fzpz` with Fritzing's **File > Import...**.
Parts plug into its holes as they do into Fritzing's own breadboards.

## Holes and internal connections

45 holes on a 2.54 mm grid, 9 across and 5 down. The five holes of each of the
9 vertical groups are joined. The groups are not joined to each other, and there
are no power rails. A groove sets each end group apart from the middle seven.

Only `1`-`7` are printed on the part, under the middle seven groups. The other
names in the part are ours, for Fritzing's tooltips:

| Name | Meaning |
|---|---|
| `A`-`E` | the hole in a group, top to bottom |
| `L`, `R` | the unnumbered group at the left and right end |

So `C4` is the middle hole of the group printed `4`, and `AL` is the top left
hole.

## Sources

- The maker's drawing, [zy-45.pdf](https://akizukidenshi.com/goodsaffix/zy-45.pdf):
  the pitch, the outline (25.16 x 20 mm, with a 3 x 2 mm notch in each corner),
  and the groups of five.
- The product photos: the internal wiring and the printed numbers.

The sizes of the holes, the grooves and the digits are scaled from the drawing.
The colours are chosen by eye. The two pegs on the underside and the height
(12.2 mm) are not modelled.

## Rebuilding

```
python3 make_part.py .
```

writes the `.fzp`, the two SVGs in `svg/` and `ZY-45_Breadboard.fzpz` again.
Fritzing's schematic and PCB views use the breadboard drawing, as in its own
Mini Breadboard.
