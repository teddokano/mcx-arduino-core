// The board at work, for the videos: the drawing of docs/play/ with lit LEDs, a turning knob and pressed buttons, the sketch
// beside it, and what it prints. What moves is given as functions of the time.
const track = (list) => (t) => { // [[time, value], ...], smoothly from one to the next
  if (t <= list[0][0]) return list[0][1];
  for (let i = 1; i < list.length; i++) if (t < list[i][0]) { const [a, x] = list[i - 1], [b, y] = list[i]; return x + (y - x) * ease.io((t - a) / (b - a)); }
  return list[list.length - 1][1];
};
const during = (...spans) => (t) => (spans.some(([a, b]) => t >= a && t < b) ? 1 : 0);
const SVGNS = "http://www.w3.org/2000/svg";
const RGB = { red: [255, 45, 40], green: [40, 235, 80], blue: [60, 120, 255] };
let gradients = 0;

// A drawing `box` ([x, y, w, h], pixels) that shows `view` ([x, y, w, h], mm). m: what moves
function bench(parent, box, view, m = {}, inner = BENCH, parts = "left right") {
  const [x, y, w, h] = box, holder = el(parent, "abs", { left: x, top: y, width: w, height: h });
  holder.innerHTML = `<svg xmlns="${SVGNS}" width="${w}" height="${h}" viewBox="${view.join(" ")}">${inner}</svg>`;
  const svg = holder.firstChild, add = (tag, at) => { const e = document.createElementNS(SVGNS, tag); for (const k in at) e.setAttribute(k, at[k]); svg.appendChild(e); return e; };
  for (const p of ["left", "right"]) if (!parts.includes(p)) svg.querySelectorAll("." + p).forEach((e) => (e.style.display = "none"));
  const ids = {}; for (const c in RGB) { const id = (ids[c] = "g" + gradients++), v = RGB[c].join(","); add("defs", {}).innerHTML = `<radialGradient id="${id}"><stop offset="0" stop-color="#fff"/><stop offset=".25" stop-color="rgb(${v})" stop-opacity=".9"/><stop offset="1" stop-color="rgb(${v})" stop-opacity="0"/></radialGradient>`; }
  const light = (c, [cx, cy], r, f) => { const e = add("circle", { cx, cy, r, fill: `url(#${ids[c]})` }); e.style.mixBlendMode = "screen"; extra.push((t) => e.setAttribute("opacity", Math.sqrt(f(t)))); };
  for (const c in RGB) if (m[c]) light(c, BENCH_AT.rgb, 9, m[c]);
  if (m.led) light("red", BENCH_AT.led, 12, m.led);
  if (parts === "knob") svg.insertAdjacentHTML("beforeend", KNOB_ALONE);
  if (/left|knob/.test(parts) && inner === BENCH) { const k = add("path", { d: "M0 0 v-3.3", stroke: "#333", "stroke-width": 1, "stroke-linecap": "round" }); extra.push((t) => k.setAttribute("transform", `translate(${BENCH_AT[parts === "knob" ? "knobAlone" : "knob"]}) rotate(${(m.knob ? m.knob(t) : 0.5) * 270 - 135})`)); }
  if (m.buzzer) for (const i of [0, 1, 2]) { const e = add("circle", { cx: BENCH_AT.buzzer[0], cy: BENCH_AT.buzzer[1], fill: "none", stroke: "#2e8b57", "stroke-width": 0.8 }); extra.push((t) => { const u = (t * 2.2 + i / 3) % 1; e.setAttribute("r", 8 + 11 * u); e.setAttribute("opacity", m.buzzer(t) * (1 - u)); }); }
  for (const n of ["SW1", "SW2", "SW3"]) if (m[n]) { // a finger tip that comes down on it
    const [cx, cy] = BENCH_AT[n], e = add("circle", { cx, cy, r: 4, fill: "#ff8a00" }), ring = add("circle", { cx, cy, r: 4.4, fill: "none", stroke: "#ffd34d", "stroke-width": 0.9 });
    extra.push((t) => { const p = m[n](t); e.setAttribute("opacity", 0.8 * p); ring.setAttribute("opacity", 0.55 + 0.45 * Math.sin(t * 6)); });
  }
  if (m.finger) { const [cx, cy] = BENCH_AT.temp, e = add("g", {}); e.innerHTML = `<rect x="-4" y="-3" width="8" height="30" rx="4" fill="#f3b48b" stroke="#c98b63" stroke-width=".4"/><rect x="-2.7" y="-2.2" width="5.4" height="7.4" rx="2.6" fill="#ffe9dc"/>`; extra.push((t) => { const u = m.finger(t); e.setAttribute("opacity", Math.min(1, u * 3)); e.setAttribute("transform", `translate(${cx} ${cy + 14 * (1 - u)})`); }); }
  return { holder, svg, add };
}

const tint = (s) => esc(s).replace(/(\/\/.*$)|("[^"]*")|(^\s*#.*$)|\b(void|int|long|uint32_t|int16_t|byte|bool|volatile|const|if|else|while|return|HIGH|LOW|OUTPUT|INPUT_PULLUP|FALLING|LED_BUILTIN|LEDR|LEDG|LEDB|SW2|SW3|A\d|D\d+|PWM\d|true|false)\b|\b([a-zA-Z_]\w*)(?=\s*\()|\b(\d[\w.]*)\b/gm, (q, c, s1, h, k, f) => `<span class="${c || h ? "c" : s1 ? "s" : k ? "k" : f ? "f" : "p"}">${q}</span>`);
// The sketch in a card; marks: [[time, line or [first, last]], ...], line numbers from 1, 0 for none
function sketch(parent, box, lines, size = 27, marks = []) {
  const [x, y, w, h] = box, c = el(parent, "card abs", { left: x, top: y, width: w, height: h, overflow: "hidden" }), step = Math.round(size * 1.48), top = Math.max(18, (h - lines.length * step) / 2);
  const bar = el(c, "", { left: 0, width: w, height: step, background: "#fff0a8" });
  lines.forEach((l, i) => { el(c, "", { left: 0, top: top + i * step, width: 54, textAlign: "right", color: "#8aa8aa", fontFamily: "Menlo,monospace", fontSize: size * 0.78, lineHeight: step + "px" }, i + 1); const e = el(c, "", { left: 76, top: top + i * step, fontFamily: "Menlo,monospace", fontSize: size, lineHeight: step + "px", whiteSpace: "pre", color: "#3a4a4b" }, tint(l) || " "); e.querySelectorAll("span").forEach((q) => (q.style.position = "static")); });
  extra.push((t) => { let m = 0; for (const [a, l] of marks) if (t >= a) m = l; const [a, b] = Array.isArray(m) ? m : [m, m]; bar.style.opacity = a ? 1 : 0; bar.style.top = top + (a - 1) * step + "px"; bar.style.height = (b - a + 1) * step + "px"; });
  return c;
}
// The Serial Monitor; lines: [[time, text], ...]
function monitor(parent, box, lines, rows = 5, size = 30) {
  const [x, y, w, h] = box, c = el(parent, "abs", { left: x, top: y, width: w, height: h, background: "#0f2529", borderRadius: "22px", overflow: "hidden" });
  el(c, "", { left: 0, top: 0, width: w, height: 42, background: "#17383d", color: "#9fc6c0", fontSize: 21, lineHeight: "42px", paddingLeft: 24 }, "Serial Monitor");
  const e = el(c, "", { left: 26, top: 52, width: w - 50, color: "#d9f3ea", fontFamily: "Menlo,monospace", fontSize: size, lineHeight: "1.32", whiteSpace: "pre" });
  let shown; extra.push((t) => { const s = lines.filter((l) => t >= l[0]).slice(-rows).map((l) => esc(l[1])).join("\n"); if (s !== shown) e.innerHTML = shown = s; });
  return c;
}
// A square wave; duty and hz as functions of the time (hz: waves across the picture)
function wave(parent, box, duty, hz, color, label) {
  const [x, y, w, h] = box, c = el(parent, "card abs", { left: x, top: y, width: w, height: h, overflow: "hidden" }); if (label) el(c, "", { left: 26, top: 12, fontSize: 27, fontWeight: 700, color: "#4d6667" }, label);
  c.insertAdjacentHTML("beforeend", `<svg style="left:0;top:0" width="${w}" height="${h}"><path fill="none" stroke="${color}" stroke-width="6" stroke-linejoin="round"/></svg>`); const p = c.querySelector("path"), hi = h * 0.38, lo = h * 0.82;
  extra.push((t) => { const n = hz(t), d = duty(t); if (!n || d <= 0.004 || d >= 0.996) { const v = n && d >= 0.996 ? hi : lo; p.setAttribute("d", `M0 ${v}H${w}`); return; } const step = w / n, shift = (t * 60) % step; let s = `M${-shift} ${lo}`; for (let a = -shift; a < w; a += step) s += `V${hi}H${a + step * d}V${lo}H${a + step}`; p.setAttribute("d", s); });
  return c;
}
const qr = (parent, x, y, m = 11, name = LANG) => { const q = QR[name]; return el(parent, "", { left: x, top: y, width: q.length * m, height: q.length * m }, `<svg width="${q.length * m}" height="${q.length * m}" shape-rendering="crispEdges"><path d="${q.map((row, b) => [...row].map((v, a) => (v == "1" ? `M${a * m} ${b * m}h${m}v${m}h-${m}z` : "")).join("")).join("")}" fill="#000"/></svg>`); };
const PLAY = "teddokano.github.io/mcx-arduino-core/play";
