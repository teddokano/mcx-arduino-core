// A timeline on which every property is a pure function of the time, so that any frame can be drawn on its own.
const LANG = new URLSearchParams(location.search).get("lang") || "ja";
const VIDEO = new URLSearchParams(location.search).get("v") || "start"; // or "intro", "sketches", "short", "play"
const TALL = ["short", "play"].includes(VIDEO), [WIDTH, HEIGHT] = TALL ? [1080, 1920] : [1920, 1080]; // for a phone held upright
document.documentElement.classList.toggle("tall", TALL);
const L = (o) => (typeof o === "string" ? o : o[LANG]);
const ease = {
  lin: (u) => u, out: (u) => 1 - Math.pow(1 - u, 3), io: (u) => (u < 0.5 ? 4 * u * u * u : 1 - Math.pow(-2 * u + 2, 3) / 2),
  back: (u) => 1 + 2.4 * Math.pow(u - 1, 3) + 1.4 * Math.pow(u - 1, 2),
};
const els = new Map();   // element -> {property: [segments]}
const steps = new Map(); // element -> {key: {fn, list: [[t, value]]}}
const extra = [];        // functions called with the time on every frame
const sounds = [];       // [time, name], or [time, ["square" or "soft", Hz, seconds, volume]]
const captions = [];     // [start, end, text]
const loops = [];        // [name, start, end]: parts to show again and again in the documents, without words
const DEF = { x: 0, y: 0, s: 1, o: 1, r: 0 };

function segs(el, p) {
  if (!els.has(el)) els.set(el, {});
  const m = els.get(el);
  return (m[p] = m[p] || []);
}
function valueAt(list, t, def) {
  let v = def;
  for (const g of list) {
    if (t < g.t) break;
    v = g.d > 0 && t < g.t + g.d ? g.a + (g.b - g.a) * g.e((t - g.t) / g.d) : g.b;
  }
  return v;
}
// Move the properties of el to `to`, starting at t and lasting d seconds. Calls for one property must come in time order.
function anim(el, to, t, d = 0, e = "io") {
  for (const p in to) {
    const list = segs(el, p);
    const def = p in DEF ? DEF[p] : 0;
    list.push({ t, d, a: valueAt(list, t, def), b: to[p], e: ease[e] });
  }
}
const base = (el, v) => anim(el, v, -1);
const show = (el, t, d = 0.3) => anim(el, { o: 1 }, t, d, "lin");
const hide = (el, t, d = 0.25) => anim(el, { o: 0 }, t, d, "lin");
function step(el, key, fn, t, v) { // a value that jumps: a text, a class
  if (!steps.has(el)) steps.set(el, {});
  const m = steps.get(el);
  const q = (m[key] = m[key] || { fn, list: [], cur: undefined });
  if (t < 0 && q.list.length) return; // the value at the start is already known
  q.list.push([t, v]);
}
const setHTML = (el, t, h) => step(el, "html", (v) => (el.innerHTML = v), t, h);
const setCls = (el, c, t, on) => step(el, "c-" + c, (v) => el.classList.toggle(c, v), t, on);
const sfx = (t, n) => sounds.push([+t.toFixed(3), n]);

function seek(t) {
  for (const [el, m] of els) {
    const v = {};
    for (const p in m) v[p] = valueAt(m[p], t, p in DEF ? DEF[p] : 0);
    if ("x" in v || "y" in v || "s" in v || "r" in v) {
      const tr = `translate(${v.x || 0}px,${v.y || 0}px) scale(${"s" in v ? v.s : 1}) rotate(${v.r || 0}deg)`;
      el.style.transform = tr;
    }
    if ("o" in v) { el.style.opacity = v.o; el.style.visibility = v.o <= 0.001 ? "hidden" : "visible"; }
    if ("w" in v) el.style.width = v.w + "px";
    if ("p" in v) el.style.setProperty("--p", v.p);
  }
  for (const [, m] of steps) for (const k in m) {
    let v = m[k].list[0][1];
    for (const [tt, x] of m[k].list) if (t >= tt) v = x;
    if (v !== m[k].cur) { m[k].cur = v; m[k].fn(v); }
  }
  for (const f of extra) f(t);
}

function el(parent, cls, css = {}, html = "") {
  const e = document.createElement("div");
  e.className = cls;
  for (const k in css) e.style[k] = typeof css[k] === "number" && k !== "fontWeight" && k !== "zIndex" ? css[k] + "px" : css[k];
  e.innerHTML = html;
  parent.appendChild(e);
  return e;
}
