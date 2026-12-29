// What every video is told with. T is the time in seconds; every cap() shows one sentence and runs what happens during it.
document.documentElement.lang = LANG;
let T = 0;
const chapters = [];
const JA = LANG === "ja";
const topBar = document.getElementById("top"), scenes = document.getElementById("scenes"), front = document.getElementById("front"), capBox = document.getElementById("cap");
const ideScene = document.getElementById("ideScene");
base(ideScene, { o: 0 }); base(topBar, { o: 0, y: -92 });

function cap(o, body, min = 0) {
  const s = L(o), plain = s.replace(/<br>/g, "\n").replace(/<[^>]*>/g, "");
  const read = JA ? plain.length / 7.2 + 1.3 : plain.split(/\s+/).length / 2.7 + 1.4;
  const e = el(capBox, "cap", {}, `<span>${s}</span>`);
  const t0 = T;
  let end = t0 + Math.max(read, min);
  if (body) end = Math.max(end, body(t0 + 0.35) || 0);
  base(e, { o: 0, y: 14 });
  anim(e, { o: 1, y: 0 }, t0, 0.3, "out"); hide(e, end - 0.2, 0.2);
  captions.push([t0, end, plain]);
  T = end;
}
const pause = (d) => { T += d; };

// ---- the four steps at the top
const STEPS = [{ ja: "IDEにボードを追加", en: "Add the boards" }, { ja: "ボードをつなぐ", en: "Connect the board" }, { ja: "LEDを点滅させる", en: "Blink the LED" }, { ja: "文字を表示する", en: "Show some text" }];
const chips = (VIDEO === "start" ? STEPS : []).map((s, i) => { const c = el(topBar, "chip", { left: 40 + i * 465 }, `<b>${i + 1}</b>${L(s)}`); return c; });
function stage(n, t) { chips.forEach((c, i) => { setCls(c, "on", -1, false); setCls(c, "done", -1, false); setCls(c, "on", t, i === n); setCls(c, "done", t, i < n); }); }
function scene() { const e = el(scenes, "abs scene"); base(e, { o: 0 }); return e; }
const enter = (s, t = T + 0.15, d = 0.35) => show(s, t, d);
const leave = (s, t = T, d = 0.2) => hide(s, t, d);

// The page between the steps
function divider(n, sub) {
  const s = scene();
  const t = T;
  stage(n, t); chapters.push([t, L(STEPS[n])]);
  const num = el(s, "ctr", { left: 660, top: 130, width: 600, fontSize: 210, fontWeight: 800, color: "#00797f", lineHeight: "260px" }, n + 1);
  el(s, "ctr h1", { left: 0, top: 400, width: 1920, fontSize: 84 }, L(STEPS[n]));
  el(s, "ctr", { left: 0, top: 540, width: 1920, fontSize: 40, color: "#4d6667", fontWeight: 600 }, L(sub));
  enter(s, t + 0.2); base(num, { s: 0.6 }); anim(num, { s: 1 }, t, 0.5, "back"); sfx(t + 0.1, "step");
  T = t + 2.6; leave(s, T - 0.3);
}

// The page between the parts of the video, in the other color
function door(title, sub, chapter) {
  const s = el(document.body, "abs scene", { height: 1080, zIndex: 10 }), t = T; // over the whole picture
  base(s, { o: 0 });
  if (chapter) chapters.push([t, L(title)]);
  el(s, "", { left: 0, top: 0, width: 1920, height: 1080, background: "linear-gradient(120deg,#00797f,#00a08a)" });
  const h = el(s, "ctr h1", { left: 0, top: 385, width: 1920, fontSize: 118, color: "#fff" }, L(title));
  const l = el(s, "", { left: 860, top: 567, width: 200, height: 10, borderRadius: "5px", background: "#ffd34d" });
  const b = el(s, "ctr", { left: 0, top: 615, width: 1920, fontSize: 44, fontWeight: 600, color: "#e3f6f3" }, L(sub));
  enter(s, t, 0.3); base(h, { o: 0, y: 30 }); anim(h, { o: 1, y: 0 }, t + 0.2, 0.45, "out"); base(l, { o: 0, s: 0.2 }); anim(l, { o: 1, s: 1 }, t + 0.45, 0.4, "out");
  base(b, { o: 0 }); show(b, t + 0.6); sfx(t + 0.2, "step");
  T = t + 3; leave(s, T - 0.3, 0.3);
}

// ---- boards
function board(parent, name, x, y, k) { // k: pixels per mm
  const b = BOARDS[name], g = el(parent, "abs", { left: x, top: y, width: b.w * k, height: b.h * k });
  g.innerHTML = `<svg width="${b.w * k}" height="${b.h * k}" viewBox="0 0 ${b.w} ${b.h}" style="overflow:visible;filter:drop-shadow(0 6px 10px rgba(0,30,30,.35))">${b.svg}</svg>`;
  const at = (mx, my) => ({ x: mx * k, y: my * k });
  const lamp = at(...b.led);
  el(g, "", { left: lamp.x - 1.4 * k, top: lamp.y - 1.4 * k, width: 2.8 * k, height: 2.8 * k, background: "#f4f4ee", borderRadius: 0.4 * k, border: "1px solid #999" });
  const small = b.small.map((p) => at(...p));
  small.forEach((p) => el(g, "", { left: p.x - 0.55 * k, top: p.y - 0.55 * k, width: 1.1 * k, height: 1.1 * k, background: "#cfd3c8", borderRadius: 0.15 * k }));
  return { g, b, k, at, x, y, lamp, small, usb: at(b.usb[1], 0), usbL: at(b.usb[0], 0) };
}
function glow(bd, p, r, color, core) {
  const e = el(bd.g, "glow", { left: p.x, top: p.y, width: r * 2, height: r * 2 });
  e.style.background = `radial-gradient(circle, ${core} 0%, ${color} 22%, transparent 68%)`;
  e.style.opacity = 0;
  return e;
}
const GREEN = ["rgba(40,235,80,.85)", "#efffee"];
const RED = ["rgba(255,45,40,.85)", "#ffeae6"];
// The LEDs that light by themselves: power at t, then MCU-Link's green one and its red one, which breathes
const breaths = [];
function lights(bd, t) {
  const [p, u, r] = bd.small.map((q, i) => glow(bd, q, 3.3 * bd.k, ...(i == 2 ? RED : GREEN)));
  [p, u, r].forEach((e) => (e.style.mixBlendMode = "screen")); // two close ones do not hide each other
  base(p, { o: 0 }); anim(p, { o: 1 }, t, 0.12); base(u, { o: 0 }); anim(u, { o: 1 }, t + 0.7, 0.12);
  breaths.push([r, t + 0.7]);
}
extra.push((t) => breaths.forEach(([e, t0]) => (e.style.opacity = t < t0 ? 0 : 0.55 - 0.45 * Math.cos((t - t0) * Math.PI))));
const blinks = [];
// on for the first half of every period between t0 and t1
function blink(e, t0, t1, period) { blinks.push({ e, t0, t1, period }); }
extra.push((t) => {
  const v = new Map();
  for (const b of blinks) { if (!v.has(b.e)) v.set(b.e, 0); if (t >= b.t0 && t < b.t1 && (((t - b.t0) % b.period) + 1e-6) < b.period / 2) v.set(b.e, 1); }
  v.forEach((o, e) => (e.style.opacity = o));
});
function plug(bd, col = "#3a4648") { // a USB-C plug above a board, its tip at (0, 0) of the element
  const k = bd.k, w = 11 * k, p = el(bd.g, "abs", { left: bd.usb.x, top: -1 * k });
  p.innerHTML = `<div style="left:${-1.1 * k}px;top:${-220 * k}px;width:${2.2 * k}px;height:${206 * k}px;background:${col}"></div>
    <div style="left:${-w / 2}px;top:${-17 * k}px;width:${w}px;height:${13 * k}px;background:${col};border-radius:${1.6 * k}px"></div>
    <div style="left:${-3.9 * k}px;top:${-4.2 * k}px;width:${7.8 * k}px;height:${5 * k}px;background:#c4cccc;border-radius:${0.8 * k}px"></div>`;
  [...p.children].forEach((c) => (c.style.position = "absolute"));
  return p;
}
function ring(parent, x, y, r, t0, t1) {
  const e = el(parent, "hl", { left: x - r, top: y - r, width: 2 * r, height: 2 * r, borderRadius: "50%", borderWidth: 8 });
  base(e, { o: 0, s: 1.5 }); anim(e, { o: 1, s: 1 }, t0, 0.35, "out"); anim(e, { s: 1.07 }, t0 + 0.5, 0.3); anim(e, { s: 1 }, t0 + 0.8, 0.3); hide(e, t1, 0.2);
}
function keys(list, t0, t1, x = 960, y = 90) { // the keys to press, shown big over the window
  const e = el(front, "card abs", { left: x - 420, top: y, width: 840, height: 150 });
  const inner = el(e, "", { left: 0, top: 0, width: 840, height: 150, display: "flex", alignItems: "center", justifyContent: "center", gap: 18, fontSize: 38, fontWeight: 700 });
  inner.style.gap = "18px";
  inner.innerHTML = list;
  base(e, { o: 0, y: -20 }); anim(e, { o: 1, y: 0 }, t0, 0.25, "out"); hide(e, t1, 0.2);
}
const K = (s) => `<span class="key" style="min-width:86px;height:80px;padding:0 20px;font-size:36px">${s}</span>`;

// Where the text to paste is: the tutorial's address, and the section, over the scene
const REPO = "github.com/teddokano/mcx-arduino-core", PAGE = L({ ja: "TUTORIAL.ja.md", en: "TUTORIAL.md" });
const SECTIONS = L({ ja: ["1. IDEにボードを追加する", "2. ボードをつなぐ", "3. LEDを点滅させる", "4. 文字を表示する"], en: ["1. Add the board to the IDE", "2. Plug the board in", "3. Blink the LED", "4. Print some text"] });
function source(n, t0, t1, y) {
  const e = el(front, "card abs", { left: n ? 210 : 130, top: y, width: n ? 1500 : 1080, height: 78, background: "#fffbe8", border: "3px solid #e0b84c", zIndex: 5 });
  el(e, "", { left: 0, top: 0, width: n ? 1494 : 1074, height: 72, display: "flex", alignItems: "center", justifyContent: "center", gap: "18px", fontSize: 29, fontWeight: 700, whiteSpace: "nowrap" },
    `<span style="position:static;font-family:Menlo,monospace;font-size:27px">${REPO}</span><span style="position:static;color:#b98a10">▶</span><span style="position:static">${PAGE}</span>` + (n ? `<span style="position:static;color:#b98a10">▶</span><span style="position:static;color:#00797f">${SECTIONS[n - 1]}</span>` : ""));
  base(e, { o: 0, y: 14 }); anim(e, { o: 1, y: 0 }, t0, 0.3, "out"); hide(e, t1, 0.2);
}

