// The story. T is the time in seconds; every cap() shows one sentence and runs what happens during it.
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
const chips = STEPS.map((s, i) => { const c = el(topBar, "chip", { left: 40 + i * 465 }, `<b>${i + 1}</b>${L(s)}`); return c; });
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

// ================================================================ opening
{
  const s = scene(), bd = board(s, "A153", 1180, 90, 7.4);
  anim(s, { o: 1 }, 0, 0.01);
  const g = glow(bd, bd.lamp, 115, ...GREEN), p = plug(bd);
  base(p, { y: 0 }); lights(bd, -9);
  blink(g, 0.6, 8, 1);
  const a = el(s, "h1", { left: 150, top: 210, fontSize: JA ? 98 : 96, lineHeight: "1.28", whiteSpace: "nowrap" }, L({ ja: "FRDMボードで<br>はじめるArduino", en: "Arduino<br>on FRDM boards" }));
  const b = el(s, "", { left: 156, top: 500, fontSize: 46, fontWeight: 700, color: "#00797f", whiteSpace: "nowrap" }, L({ ja: "インストールから、LEDが光るまで", en: "From installing to a blinking LED" }));
  base(a, { x: -40, o: 0 }); anim(a, { x: 0, o: 1 }, 0.2, 0.7, "out"); base(b, { x: -40, o: 0 }); anim(b, { x: 0, o: 1 }, 0.6, 0.7, "out");
  cap({ ja: "NXPのFRDMボードを、<b>Arduino</b>として使ってみましょう。", en: "Let's use an NXP FRDM board as an <b>Arduino</b>." }, null, 4.6);
  leave(s);
}
// ================================================================ the page to have open
{
  const s = scene(); enter(s);
  const p = el(s, "card abs", { left: 130, top: 50, width: 1010, height: 500, overflow: "hidden" }); // the tutorial, in a browser
  el(p, "", { left: 0, top: 0, width: 1010, height: 66, background: "#dfe7e7" });
  ["#f2766b", "#f5bf4f", "#61c454"].forEach((c, i) => el(p, "", { left: 26 + i * 34, top: 22, width: 22, height: 22, borderRadius: "50%", background: c }));
  el(p, "", { left: 146, top: 12, width: 830, height: 42, background: "#fff", borderRadius: "21px", lineHeight: "42px", paddingLeft: 22, fontSize: 22, color: "#445", whiteSpace: "nowrap", boxSizing: "border-box" }, `${REPO} … ${PAGE}`);
  el(p, "", { left: 50, top: 92, fontSize: 42, fontWeight: 800, whiteSpace: "nowrap" }, L({ ja: "mcx-arduino-core 入門チュートリアル", en: "mcx-arduino-core Tutorial" }));
  SECTIONS.forEach((x, i) => el(p, "", { left: 50, top: 176 + i * 76, width: 900, height: 60, lineHeight: "60px", paddingLeft: 16, fontSize: 35, fontWeight: 700, color: "#00797f", whiteSpace: "nowrap", borderRadius: "10px" }, x));
  const c = el(s, "card abs", { left: 1240, top: 50, width: 550, height: 500 }), q = QR[LANG], m = 11;
  el(c, "", { left: (550 - q.length * m) / 2, top: 32, width: q.length * m, height: q.length * m }, `<svg width="${q.length * m}" height="${q.length * m}" shape-rendering="crispEdges"><path d="${q.map((row, y) => [...row].map((v, x) => (v == "1" ? `M${x * m} ${y * m}h${m}v${m}h-${m}z` : "")).join("")).join("")}" fill="#000"/></svg>`);
  el(c, "ctr", { left: 0, top: 440, width: 550, fontSize: 28, fontWeight: 700, color: "#4d6667" }, L({ ja: "スマートフォンでも開けます", en: "It opens on a phone too" }));
  const u = el(s, "ctr abs", { left: 130, top: 590, width: 1660, height: 150, background: "#fffbe8", border: "4px solid #e0b84c", borderRadius: "22px", boxSizing: "border-box" });
  el(u, "ctr", { left: 0, top: 16, width: 1652, fontFamily: "Menlo,monospace", fontSize: 50, fontWeight: 700, whiteSpace: "nowrap" }, REPO);
  el(u, "ctr", { left: 0, top: 86, width: 1652, fontSize: 33, fontWeight: 700, color: "#00797f", whiteSpace: "nowrap" }, L({ ja: `このページの中の「${PAGE}」　※動画の説明欄にもリンクがあります`, en: `then ${PAGE} on that page (also linked in the description)` }));
  [p, c, u].forEach((e, i) => { base(e, { o: 0, y: 40 }); anim(e, { o: 1, y: 0 }, T + 0.3 + i * 0.4, 0.45, "out"); sfx(T + 0.35 + i * 0.4, "pop"); });
  cap({ ja: "はじめに、<b>チュートリアルのページ</b>を開いておきましょう。<br>貼り付けるURLやサンプルコードは、ここからコピーできます。", en: "First, open the <b>tutorial page</b>.<br>You can copy the URL and the sample code from it." }, null, 8.5);
  leave(s);
}
// ================================================================ what you need
door({ ja: "用意するもの", en: "What you need" }, { ja: "始める前に、3つそろえましょう", en: "Three things to have before you start" }, true);
{
  const s = scene(); enter(s);
  const card = (i, title, sub) => {
    const c = el(s, "card abs", { left: 130 + i * 570, top: 70, width: 520, height: 660 });
    el(c, "ctr", { left: 0, top: 480, width: 520, fontSize: 42, fontWeight: 800 }, title);
    const d = el(c, "ctr", { left: 14, top: 548, width: 492, whiteSpace: "nowrap", fontSize: JA ? 25 : 27, lineHeight: "1.5", color: "#4d6667", fontWeight: 600 }, sub);
    base(c, { o: 0, y: 40 }); anim(c, { o: 1, y: 0 }, T + 0.3 + i * 0.75, 0.45, "out"); sfx(T + 0.35 + i * 0.75, "pop");
    return { c, d };
  };
  const c1 = card(0, L({ ja: "FRDMボード", en: "FRDM board" }), "MCXA153 / MCXA156 / MCXN947<br>MCXN236 / MCXC444");
  board(c1.c, "A153", 162, 50, 3.7 + 0).g.style.zIndex = 1;
  el(c1.c, "ctr", { left: 0, top: 424, width: 520, fontSize: 25, color: "#00797f", fontWeight: 700 }, L({ ja: "どれか1枚", en: "any one of these" }));
  const c2 = card(1, L({ ja: "USB-Cケーブル", en: "USB-C cable" }), L({ ja: "データ通信ができるもの", en: "one that carries data" }));
  el(c2.c, "", { left: 60, top: 110, width: 400, height: 300 }, `<svg width="400" height="300" fill="none"><path d="M90 78 C90 260 200 270 200 160 S310 40 310 222" stroke="#3a4648" stroke-width="16" stroke-linecap="round"/>
   <rect x="62" y="30" width="56" height="60" rx="9" fill="#3a4648"/><rect x="71" y="8" width="38" height="24" rx="5" fill="#b9c4c4"/><rect x="282" y="210" width="56" height="60" rx="9" fill="#3a4648"/><rect x="291" y="268" width="38" height="24" rx="5" fill="#b9c4c4"/></svg>`);
  const c3 = card(2, "Arduino IDE 2", "arduino.cc/en/software");
  el(c3.c, "", { left: 85, top: 110, width: 350, height: 260 }, `<svg width="350" height="260"><rect x="3" y="3" width="344" height="220" rx="12" fill="#fff" stroke="#9fb3b3" stroke-width="5"/><path d="M5 60V16a11 11 0 0 1 11-11h318a11 11 0 0 1 11 11v44z" fill="#006d70"/><circle cx="38" cy="33" r="15" fill="#7fcbcd"/><circle cx="78" cy="33" r="15" fill="#7fcbcd"/><rect x="108" y="20" width="130" height="26" fill="#fff"/>
   <g fill="#cfdcdc"><rect x="30" y="84" width="130" height="12" rx="6"/><rect x="50" y="110" width="200" height="12" rx="6"/><rect x="50" y="136" width="150" height="12" rx="6"/><rect x="30" y="162" width="60" height="12" rx="6"/></g><rect x="120" y="224" width="110" height="26" fill="#b9c8c8"/></svg>`);
  cap({ ja: "用意するものは3つ。<b>ボード</b>、<b>USB-Cケーブル</b>、<b>Arduino IDE</b>です。", en: "You need three things: a <b>board</b>, a <b>USB-C cable</b>, and the <b>Arduino IDE</b>." }, null, 5.2);
  cap({ ja: "ケーブルは、<b>データ通信ができるもの</b>を使います。<br>充電専用のケーブルでは動きません。", en: "The cable must be able to <b>carry data</b>.<br>A charge-only cable will not work." }, (t) => {
    anim(c2.c, { s: 1.06 }, t, 0.4); const m = el(c2.c, "hl", { left: -10, top: -10, width: 540, height: 680, borderRadius: "30px" }); base(m, { o: 0 }); show(m, t);
    return t + 4;
  });
  leave(s);
}
// ================================================================ the way
door({ ja: "さあ、はじめよう！", en: "Let's get started!" }, { ja: "4つのステップで進みます", en: "Four steps to go" });
{
  const s = scene(); enter(s);
  const t = T;
  anim(topBar, { o: 1, y: 0 }, t + 3.4, 0.5, "out"); stage(-1, -1);
  STEPS.forEach((x, i) => {
    const r = el(s, "card abs", { left: 460, top: 60 + i * 172, width: 1000, height: 144 });
    el(r, "ctr", { left: 34, top: 27, width: 90, height: 90, borderRadius: "50%", background: "#00797f", color: "#fff", fontSize: 50, lineHeight: "90px", fontWeight: 800 }, i + 1);
    el(r, "", { left: 168, top: 0, lineHeight: "144px", fontSize: 54, fontWeight: 700, whiteSpace: "nowrap" }, L(x));
    base(r, { o: 0, x: 60 }); anim(r, { o: 1, x: 0 }, t + 0.3 + i * 0.5, 0.45, "out"); sfx(t + 0.35 + i * 0.5, "pop");
  });
  cap({ ja: "この4つの順に進めます。", en: "We will go through these four steps." }, null, 4.4);
  leave(s);
}
// ================================================================ 1: add the boards
divider(0, { ja: "最初に一度だけ行います", en: "You do this only once" });
let v3;
setHTML(codeEl, -1, codeHTML(EMPTY)); setHTML(boardBox, -1, "Select Board"); setHTML(status, -1, "");
{
  anim(cam, { x: 960 - 780 * 0.9, y: 405 - 430 * 0.9, s: 0.9 }, T - 0.4, 0);
  show(ideScene, T - 0.25, 0.4); show(ptr, T, 0.3);
  cap({ ja: "Arduino IDEを開いて、<b>File → Preferences...</b> を選びます。", en: "Open the Arduino IDE and choose <b>File → Preferences...</b>" }, (t) => {
    camTo(330, 260, 1.55, t, 1.0);
    let u = clickAt(MB.File, t + 0.5, 0.9); bar("File", u, true); open(mFile, u);
    move(mFile.at[10], u + 0.6, 0.9); hot(mFile, 10, u + 1.45);
    const g = el(front, "tag", { left: 640, top: 690, height: 70, fontSize: 38, background: "#00797f" }, "Windows / Linux"); base(g, { o: 0 }); show(g, u + 0.3); hide(g, u + 8.2);
    return u + 3.4;
  });
  cap({ ja: "Macでは、<b>Arduino IDE</b>メニューの中にあります。", en: "On a Mac, it is in the <b>Arduino IDE</b> menu." }, (t) => {
    const m = el(front, "card abs", { left: 960, top: 90, width: 820, height: 560 });
    el(m, "", { left: 34, top: 22, fontSize: 34, fontWeight: 800, color: "#00797f" }, "Mac");
    el(m, "", { left: 0, top: 84, width: 820, height: 58, background: "#e6e9ea" });
    ["", "Arduino IDE", "File", "Edit", "Sketch", "Tools", "Help"].forEach((w, i) => el(m, "", { left: [26, 68, 268, 346, 424, 536, 636][i], top: 84, lineHeight: "58px", fontSize: 28, fontWeight: i === 1 ? 800 : 500, whiteSpace: "nowrap", fontFamily: "Helvetica Neue" }, w));
    const d = el(m, "menu", { left: 50, top: 146, width: 430, height: 350 });
    [["About Arduino IDE", ""], ["Preferences...", "⌘ ,"], ["Advanced", "›"], ["Services", "›"], ["Hide Arduino IDE", "⌘ H"], ["Quit Arduino IDE", "⌘ Q"]].forEach(([a, b], i) => el(d, "mi" + (i === 1 ? " hot" : ""), { top: 10 + i * 55, height: 50, lineHeight: "50px", fontSize: 28, fontFamily: "Helvetica Neue" }, `${a}<i style="font-size:25px">${b}</i>`));
    const h1 = el(m, "hl", { left: 56, top: 86, width: 186, height: 54 }), h2 = el(m, "hl", { left: 46, top: 208, width: 440, height: 56 });
    [h1, h2].forEach((h, i) => { base(h, { o: 0 }); show(h, t + 0.5 + i * 0.5, 0.2); });
    base(m, { o: 0, x: 60 }); anim(m, { o: 1, x: 0 }, t, 0.4, "out"); sfx(t, "pop");
    hide(m, t + 4.2);
    return t + 4.5;
  });
  let v;
  cap({ ja: "開いた画面の下のほうに、<br><b>Additional boards manager URLs</b> という欄があります。", en: "Near the bottom of this window, find<br><b>Additional boards manager URLs</b>." }, (t) => {
    click(t); close(mFile, t + 0.05); bar("File", t + 0.05, false); show(shade, t + 0.1, 0.2); show(dlg, t + 0.1, 0.2);
    camTo(780, 440, 0.95, t + 0.2, 0.7); camTo(820, 560, 1.5, t + 1.5, 1.0);
    mark(332, 576, 824, 58, t + 2.6, t + 5.2);
    return t + 5.3;
  });
  cap({ ja: "ここに、<b>チュートリアルの1節にあるURL</b>を<br>コピーして貼り付けます。", en: "Copy the <b>URL in section 1 of the tutorial</b>,<br>and paste it here." }, (t) => {
    source(1, t, t + 4.6, 14);
    let u = clickAt(URLF, t, 0.8);
    keys(`${K("Ctrl")}+${K("V")}<span style="font-weight:600;font-size:30px;margin-left:24px">Mac: </span>${K("⌘")}+${K("V")}`, u + 0.2, u + 3.4);
    setHTML(urlText, -1, ""); setHTML(urlText, u + 1.1, "https://raw.githubusercontent.com/teddokano/mcx-arduino-core/ma..."); sfx(u + 1.1, "key");
    return u + 3.6;
  });
  cap({ ja: "<b>OK</b> を押して閉じます。", en: "Press <b>OK</b> to close it." }, (t) => {
    mark(1096, 666, 118, 48, t + 0.1, t + 1.5);
    let u = clickAt(OKB, t + 0.3, 0.9); hide(dlg, u + 0.1, 0.2); hide(shade, u + 0.1, 0.2);
    return u + 0.9;
  });
  cap({ ja: "次に、左の上から2番目の<b>基板のアイコン</b>を押します。<br><b>Boards Manager</b>が開きます。", en: "Next, press the <b>board icon</b>, second from the top on the left.<br>The <b>Boards Manager</b> opens." }, (t) => {
    camTo(330, 380, 1.55, t, 0.9);
    mark(4, IC[1] - 26, 52, 52, t + 0.8, t + 2.6);
    let u = clickAt({ x: 30, y: IC[1] }, t + 0.9, 1.0); show(bm, u + 0.05, 0.15); anim(editor, { x: 400 }, u + 0.05, 0.15);
    return u + 2.6;
  });
  cap({ ja: "検索の欄に <b>nxp mcx</b> と入れます。", en: "Type <b>nxp mcx</b> in the search box." }, (t) => {
    let u = clickAt({ x: SIDE + 180, y: BODY + 63 }, t, 0.7);
    setHTML(bmFind, -1, "Filter your search..."); setHTML(bmFind, u + 0.05, "|");
    "nxp mcx".split("").forEach((c, i, a) => { setHTML(bmFind, u + 0.4 + i * 0.16, `<span style="color:#222;position:static">${a.slice(0, i + 1).join("")}|</span>`); sfx(u + 0.4 + i * 0.16, "key"); });
    show(bmList, u + 2.0, 0.2);
    return u + 2.8;
  });
  cap({ ja: "似た名前が並びます。選ぶのは、<b>by Tedd OKANO</b> と書かれた<br><b>NXP FRDM MCX Series</b> です。", en: "You will see similar names. Choose <b>NXP FRDM MCX Series</b><br><b>by Tedd OKANO</b>." }, (t) => {
    camTo(420, 560, 1.75, t, 0.9);
    mark(OURS.x, OURS.y, OURS.w, OURS.h, t + 0.9, t + 5.4, L({ ja: "こちら", en: "This one" }));
    return t + 5.7;
  });
  cap({ ja: "INSTALLの左は、<b>バージョン</b>の番号です。<br>最新のものが選ばれているので、<b>そのままで大丈夫</b>です。", en: "Left of INSTALL is the <b>version</b>. The latest one<br>is already chosen, so <b>leave it as it is</b>." }, (t) => {
    mark(VERBOX.x - 6, VERBOX.y - 6, VERBOX.w + 12, VERBOX.h + 12, t + 0.3, t + 6.2, L({ ja: "番号は時期によって変わります", en: "This number changes over time" }), "above", 24);
    return t + 6.5;
  });
  cap({ ja: "<b>INSTALL</b> を押します。数百MBをダウンロードするので、<br><b>数分</b>かかります。終わるまで待ちましょう。", en: "Press <b>INSTALL</b>. It downloads several hundred MB,<br>so it takes <b>a few minutes</b>. Wait until it finishes." }, (t) => {
    let u = clickAt(INSTALL, t, 0.9);
    setHTML(ours.i, -1, "INSTALL"); setHTML(ours.i, u + 0.1, "INSTALLING"); anim(ours.i, { o: 0.55 }, u + 0.1, 0.1);
    const w = el(front, "card abs", { left: 1130, top: 250, width: 560, height: 260 });
    el(w, "ctr", { left: 0, top: 40, width: 560, fontSize: 40, fontWeight: 800 }, L({ ja: "インストール中", en: "Installing" }));
    el(w, "", { left: 60, top: 128, width: 440, height: 26, borderRadius: "13px", background: "#d7e3e3" });
    const b = el(w, "", { left: 60, top: 128, height: 26, borderRadius: "13px", background: "#00a08a" });
    el(w, "ctr", { left: 0, top: 182, width: 560, fontSize: 30, color: "#4d6667", fontWeight: 600 }, L({ ja: "動画では早送りしています", en: "sped up in this video" }));
    base(b, { w: 0 }); base(w, { o: 0 }); show(w, u + 0.3); anim(b, { w: 440 }, u + 0.6, 4.4, "lin"); hide(w, u + 5.4);
    return v = u + 5.7;
  });
  cap({ ja: "<b>installed</b> と出たら完了です。", en: "When it says <b>installed</b>, you are done." }, (t) => {
    setHTML(ours.b, -1, "by Tedd OKANO"); setHTML(ours.b, t, 'by Tedd OKANO   <span style="position:static;background:#00797f;color:#fff;border-radius:4px;padding:2px 8px;font-size:15px">' + VERSION + ' installed</span>');
    anim(ours.i, { o: 0 }, t, 0.1); sfx(t + 0.1, "done");
    mark(OURS.x + 150, OURS.y + 34, 130, 42, t + 0.4, t + 2.9);
    return t + 3.1;
  });
  hide(ideScene, T - 0.1, 0.3); 
  const s = scene(); enter(s, T + 0.1);
  const row = (y, a, b) => {
    const r = el(s, "card abs", { left: 260, top: y, width: 1400, height: 220 });
    el(r, "", { left: 60, top: 38, fontSize: 48, fontWeight: 800, color: "#00797f" }, a); el(r, "", { left: 60, top: 122, fontSize: 36, fontWeight: 600 }, b);
    return r;
  };
  row(150, "Linux", L({ ja: "コマンドを2つ、一度だけ実行します", en: "Run two commands, once" })); row(420, "FRDM-MCXC444", L({ ja: "NXPのLinkServerもインストールします", en: "Install NXP's LinkServer as well" }));
  cap({ ja: "<b>Linux</b>の方と、<b>FRDM-MCXC444</b>の方は、準備がもう1つあります。<br>チュートリアルの<b>1節</b>を見てください。", en: "On <b>Linux</b>, or with an <b>FRDM-MCXC444</b>, there is one more thing to do.<br>See <b>section 1</b> of the tutorial." }, null, 6);
  leave(s);
}
// ================================================================ 2: connect the board
divider(1, { ja: "USBコネクタは2つ。使うのは右側です", en: "Two USB connectors: use the one on the right" });
{
  const s = scene(); enter(s);
  const bd = board(s, "A153", 792, 215, 6.4);
  const name = (x, t, c, right) => { const e = el(bd.g, "lab", { left: x, top: -86, fontSize: 40, color: c, textAlign: "center" }, t); return e; };
  const lp = bd.usbL, rp = bd.usb; let lit;
  cap({ ja: "ボードを、USBコネクタが<b>上</b>になるように置きます。<br>コネクタは<b>2つ</b>あります。", en: "Place the board with its USB connectors at the <b>top</b>.<br>There are <b>two</b> of them." }, (t) => {
    base(bd.g, { r: 90, s: 0.85 }); anim(bd.g, { r: 0, s: 1 }, t + 0.5, 1.0);
    ring(bd.g, lp.x, 16, 44, t + 2.2, t + 5.0); ring(bd.g, rp.x, 16, 44, t + 2.5, t + 5.0);
    return t + 5.2;
  });
  cap({ ja: "使うのは<b>右側</b>です。<b>MCU-Link</b>という名前です。", en: "Use the one on the <b>right</b>. It is called <b>MCU-Link</b>." }, (t) => {
    ring(bd.g, rp.x, 16, 50, t + 0.1, t + 3.9);
    const a = el(s, "tag", { left: 1090, top: 176, height: 78, fontSize: 44 }, L({ ja: "右側：MCU-Link", en: "Right: MCU-Link" }));
    base(a, { o: 0 }); show(a, t + 0.3); hide(a, t + 9.5);
    const x = el(s, "lab", { left: 330, top: 192, width: 440, textAlign: "right", fontSize: 34, color: "#7b8d8e" }, L({ ja: "左側は使いません", en: "not the left one" }));
    base(x, { o: 0 }); show(x, t + 0.8); hide(x, t + 9.5);
    return t + 4.1;
  });
  cap({ ja: "ケーブルを挿します。もう一方は、パソコンにつなぎます。", en: "Plug the cable in, and the other end into your computer." }, (t) => {
    const p = plug(bd); base(p, { y: -300, o: 0 }); show(p, t, 0.1); anim(p, { y: -60 }, t, 0.9); anim(p, { y: 0 }, t + 1.2, 0.3, "out"); sfx(t + 1.45, "plug");
    lights(bd, t + 1.9); lit = t + 1.9;
    const g = el(s, "tag", { left: 400, top: 348, height: 62, fontSize: 34, background: "#1f9d45" }, L({ ja: "電源のランプが点く", en: "The power light is on" }));
    base(g, { o: 0 }); show(g, t + 2.3);
    return t + 4.2;
  });
  cap({ ja: "<b>MCU-Link</b>の、緑と赤のLEDも点きます。<br>赤が明るくなったり暗くなったりしても、<b>故障ではありません</b>。", en: "Two LEDs of <b>MCU-Link</b> light up too: a green and a red one.<br>The red one fades in and out. That is <b>normal</b>." }, (t) => {
    const [, u, r] = bd.small; ring(bd.g, (u.x + r.x) / 2, u.y, 40, t + 0.2, t + 6);
    const z = 22, lens = el(s, "abs", { left: 1230, top: 190, width: 400, height: 400, borderRadius: "50%", overflow: "hidden", border: "8px solid #fff", background: "#1c1b1f", boxShadow: "0 8px 26px rgba(0,30,30,.3)" }); // the two, enlarged
    lights(board(lens, "A153", 192 - 34.55 * z, 192 - 30.9 * z, z), lit);
    base(lens, { o: 0, s: 0.4 }); anim(lens, { o: 1, s: 1 }, t + 0.4, 0.45, "out");
    const m = el(s, "tag", { left: 1230, top: 618, width: 400, height: 66, fontSize: 36, justifyContent: "center", background: "#00797f" }, L({ ja: "赤く光っても正常", en: "Red is normal" }));
    base(m, { o: 0 }); show(m, t + 0.9);
    return t + 6;
  });
  leave(s);
  const s2 = scene(); enter(s2);
  cap({ ja: "ほかのボードでも同じです。どれも<b>右側</b>につなぎます。", en: "The other boards are the same: use the connector on the <b>right</b>." }, (t) => {
    ["A153", "A156", "N947", "N236", "C444"].forEach((n, i) => {
      const b = board(s2, n, 105 + i * 360, 190, 5.0), p = plug(b);
      lights(b, t + 1.0 + i * 0.3); base(p, { y: -160 }); anim(p, { y: 0 }, t + 0.5 + i * 0.3, 0.5, "out"); sfx(t + 0.95 + i * 0.3, "plug");
      ring(b.g, b.usb.x, 12, 46, t + 2.3, t + 6);
      el(s2, "ctr lab", { left: 105 + i * 360 - 40, top: 762, width: 347, fontSize: 32 }, "FRDM-MCX" + n);
    });
    return t + 5.6;
  });
  leave(s2);
}
{
  T += 0.1;
  hide(bm, T - 0.3, 0); anim(editor, { x: 0 }, T - 0.3, 0); anim(ptr, { x: 700, y: 420 }, T - 0.3, 0);
  anim(cam, { x: 960 - 780 * 0.9, y: 405 - 430 * 0.9, s: 0.9 }, T - 0.3, 0); show(ideScene, T, 0.4);
  cap({ ja: "IDEに戻り、<b>Tools → Board → NXP FRDM MCX Series</b> と進んで、<br><b>自分のボード</b>を選びます。", en: "Back in the IDE, go to <b>Tools → Board → NXP FRDM MCX Series</b><br>and choose <b>your board</b>." }, (t) => {
    camTo(700, 330, 1.3, t, 1.0);
    let u = clickAt(MB.Tools, t + 0.4, 0.8); bar("Tools", u, true); open(mTools, u);
    move(mTools.at[9], u + 0.5, 0.8); hot(mTools, 9, u + 1.2); open(mBoard, u + 1.45);
    move({ x: 700, y: mTools.at[9].y }, u + 1.9, 0.4); move(mBoard.at[3], u + 2.4, 0.5); hot(mBoard, 3, u + 2.75); open(mName, u + 3.0);
    move({ x: 1366, y: mBoard.at[3].y }, u + 3.5, 0.6); hot(mName, 0, u + 3.8);
    mark(996, mName.at[0].top + 0, 392, 172, u + 4.2, u + 6.9);
    const e = el(marks, "tag", { left: 996, top: mName.at[4].top + 56, height: 52, fontSize: 28 }, L({ ja: "この中から、自分のボードを", en: "Pick your board here" })); base(e, { o: 0 }); show(e, u + 4.4); hide(e, u + 6.9);
    click(u + 7.4);
    const z = u + 7.5; [mTools, mBoard, mName].forEach((m) => close(m, z)); bar("Tools", z, false);
    setHTML(boardBox, z, "FRDM-MCXA153 (mcx-arduino-core)"); setHTML(status, z, "FRDM-MCXA153 (mcx-arduino-core) [not connected]");
    return z + 1.0;
  });
  cap({ ja: "次に、<b>Tools → Port</b> で、つないだボードのポートを選びます。", en: "Then, in <b>Tools → Port</b>, choose your board's port." }, (t) => {
    let u = clickAt(MB.Tools, t, 0.8); bar("Tools", u, true); open(mTools2, u);
    move(mTools2.at[10], u + 0.5, 0.8); hot(mTools2, 10, u + 1.2); open(mPort, u + 1.45);
    move({ x: 700, y: mTools2.at[10].y }, u + 1.9, 0.4); move(mPort.at[1], u + 2.4, 0.5); hot(mPort, 1, u + 2.8);
    mark(666, mPort.at[1].top, 460, 34, u + 3.0, u + 4.6);
    return u + 4.8;
  });
  cap({ ja: "ポートの名前は、パソコンによって違います。", en: "Port names differ from computer to computer." }, (t) => {
    const m = el(front, "card abs", { left: 1000, top: 60, width: 860, height: 330 });
    [["Windows", "COM3"], ["Mac", "/dev/cu.usbmodem..."], ["Linux", "/dev/ttyACM0"]].forEach(([a, b], i) => {
      el(m, "", { left: 40, top: 26 + i * 96, lineHeight: "86px", fontSize: 38, fontWeight: 800, color: "#00797f" }, a); el(m, "", { left: 270, top: 26 + i * 96, lineHeight: "86px", fontSize: 38, fontFamily: "Menlo" }, b);
    });
    base(m, { o: 0, x: 50 }); anim(m, { o: 1, x: 0 }, t, 0.35, "out"); hide(m, t + 4.6); sfx(t, "pop");
    click(t + 4.9); const z = t + 5.0; [mTools2, mPort].forEach((q) => close(q, z)); bar("Tools", z, false);
    setHTML(status, z, "FRDM-MCXA153 (mcx-arduino-core) on COM3");
    return z + 0.6;
  });
  hide(ideScene, T, 0.3);
  const s = scene(); enter(s, T + 0.05);
  const w = el(s, "card abs", { left: 260, top: 110, width: 1400, height: 580 });
  el(w, "", { left: 70, top: 50, fontSize: 54, fontWeight: 800, color: "#e8332a" }, L({ ja: "ポートが出ないときは", en: "No port in the list?" }));
  [{ ja: "ケーブルを<b>別のもの</b>に替える", en: "Try <b>another cable</b>" }, { ja: "<b>右側</b>（MCU-Link）に挿してあるか見る", en: "Use the connector on the <b>right</b> (MCU-Link)" }, { ja: "一度抜いて、挿し直す", en: "Unplug it and plug it in again" }].forEach((x, i) => {
    const r = el(w, "", { left: 80, top: 170 + i * 125, width: 1250, height: 100, lineHeight: "100px", fontSize: 45, fontWeight: 600 }, `<span style="display:inline-block;width:64px;height:64px;line-height:64px;border-radius:50%;background:#00797f;color:#fff;text-align:center;margin-right:32px;font-weight:800;font-size:36px">${i + 1}</span>${L(x)}`);
    base(r, { o: 0, x: 30 }); anim(r, { o: 1, x: 0 }, T + 0.4 + i * 0.7, 0.35, "out");
  });
  cap({ ja: "ポートが出ないときは、まず<b>ケーブル</b>を替えてみてください。", en: "If no port appears, try <b>another cable</b> first." }, null, 5.6);
  leave(s);
}
// ================================================================ 3: blink
divider(2, { ja: "はじめてのスケッチを書き込みます", en: "Upload your first sketch" });
const ON = JA ? "点灯" : "on", OFF = JA ? "消灯" : "off";
function uploading(t, len) { // from the click at t: the messages at the bottom right; returns when it is done
  hide(mon, t + 0.05, 0); show(panel, t + 0.1, 0.1); show(outBars, t + 0.1, 0.1);
  anim(tabLine, { x: 0, w: 58 }, t + 0.1, 0);
  show(tCompile, t + 0.2, 0.15); anim(tCompile.bar, { w: 0 }, t, 0); anim(tCompile.bar, { w: 408 }, t + 0.3, len / 2, "lin"); hide(tCompile, t + 0.3 + len / 2, 0.1);
  const u = t + 0.5 + len / 2;
  show(tUpload, u, 0.15); anim(tUpload.bar, { w: 0 }, t, 0); anim(tUpload.bar, { w: 408 }, u, len / 2, "lin"); hide(tUpload, u + len / 2, 0.1);
  const z = u + len / 2 + 0.2; show(tDone, z, 0.15); sfx(z, "done"); hide(tDone, z + 3, 0.2);
  return z;
}
{
  anim(cam, { x: 960 - 780 * 0.9, y: 405 - 430 * 0.9, s: 0.9 }, T - 0.4, 0); anim(ptr, { x: 640, y: 400 }, T - 0.4, 0); show(ideScene, T - 0.2, 0.4);
  cap({ ja: "<b>File → New Sketch</b> で、新しいスケッチを開きます。<br>スケッチとは、プログラムのことです。", en: "Choose <b>File → New Sketch</b>.<br>A “sketch” is what Arduino calls a program." }, (t) => {
    camTo(400, 280, 1.45, t, 0.9);
    let u = clickAt(MB.File, t + 0.4, 0.8); bar("File", u, true); open(mFile, u); move(mFile.at[0], u + 0.4, 0.5); hot(mFile, 0, u + 0.8);
    click(u + 1.5); close(mFile, u + 1.6); bar("File", u + 1.6, false); setHTML(winTitle, -1, "sketch_dec24a | Arduino IDE"); setHTML(winTitle, u + 1.7, "sketch_dec24b | Arduino IDE"); setHTML(tab, -1, "sketch_dec24a.ino"); setHTML(tab, u + 1.7, "sketch_dec24b.ino");
    anim(editor, { o: 0 }, u + 1.6, 0.05); anim(editor, { o: 1 }, u + 1.85, 0.2);
    return u + 3.4;
  });
  cap({ ja: "はじめから入っている文字を、<b>全部</b>選んで消します。", en: "Select <b>everything</b> that is already there, and delete it." }, (t) => {
    let u = clickAt({ x: 860, y: 440 }, t, 0.7);
    keys(`${K("Ctrl")}+${K("A")}<span style="font-weight:600;font-size:30px;margin-left:24px">Mac: </span>${K("⌘")}+${K("A")}`, u + 0.1, u + 3.1, 1250, 40);
    setHTML(codeEl, u + 0.8, codeHTML(EMPTY, true)); sfx(u + 0.8, "key"); setHTML(codeEl, u + 2.4, codeHTML([""])); sfx(u + 2.4, "key");
    return u + 3.3;
  });
  cap({ ja: "そこへ、チュートリアルの<b>3節のスケッチ</b>を<br>コピーして貼り付けます。", en: "Then copy the <b>sketch in section 3</b> of the tutorial,<br>and paste it." }, (t) => {
    source(3, t, t + 4.6, 700);
    keys(`${K("Ctrl")}+${K("V")}<span style="font-weight:600;font-size:30px;margin-left:24px">Mac: </span>${K("⌘")}+${K("V")}`, t, t + 2.6, 1250, 40);
    setHTML(codeEl, t + 1.0, codeHTML(BLINK(500, ON, OFF))); sfx(t + 1.0, "key");
    return t + 4.2;
  });
  cap({ ja: "左上の<b>右向きの矢印</b>を押すと、ボードに書き込みます。", en: "Press the <b>right arrow</b> at the top left to upload it to the board." }, (t) => {
    camTo(330, 220, 1.7, t, 0.8); mark(66, 72, 56, 56, t + 0.7, t + 3.4, "Upload", "below");
    v3 = clickAt(UP, t + 1.4, 1.2);
    return v3 + 0.9;
  });
  let z;
  cap({ ja: "初めてのときは、少し時間がかかります。<br>右下に <b>Done uploading.</b> と出たら成功です。", en: "The first time takes a little longer.<br><b>Done uploading.</b> at the bottom right means success." }, (t) => {
    camTo(1000, 560, 1.25, t - 0.2, 0.9); z = uploading(v3, 4.6);
    mark(1122, 748, 426, 74, z + 0.2, z + 2.0, L({ ja: "成功", en: "Success" }), "left", 34);
    return z + 1.9;
  });
  cap({ ja: "この表示は<b>数秒で消えます</b>。見逃しても、<br>LEDが点滅していれば大丈夫です。", en: "The message <b>goes away after a few seconds</b>. If you missed it,<br>a blinking LED tells you the same." }, null, 4.8);
  hide(ideScene, T, 0.3);

  // the sketch and the board side by side
  const s = scene(); enter(s, T);
  const code = el(s, "card abs", { left: 70, top: 60, width: 1130, height: 690 });
  el(code, "", { left: 0, top: 0, width: 1130, height: 62, background: "#006d70", borderRadius: "22px 22px 0 0" });
  const hl2 = el(code, "", { left: 20, top: 0, width: 1090, height: 102, background: "#ffec8c", borderRadius: "10px" });
  const lines = el(code, "abs", { left: 30, top: 84, width: 1090, height: 590 });
  const big = (ms, mk) => BLINK(ms, ON, OFF).map((l, i) => `<div class="code" style="position:absolute;top:${i * 56}px;font-size:31px;line-height:56px;white-space:pre">${mk ? paint(l).replace(`>${ms}<`, `><span style="background:#ff8a00;color:#fff;border-radius:6px;padding:0 6px">${ms}</span><`) : paint(l)}</div>`).join("");
  setHTML(lines, -1, big(500));
  const bd = board(s, "A153", 1340, 62, 7.7), pl = plug(bd); base(pl, { y: 0 });
  const g = glow(bd, bd.lamp, 175, ...GREEN);
  lights(bd, T - 9);
  const t0 = T;
  let t1 = 1e9, per = 1;
  const sync = [];
  const run = (a, b, p) => { blink(g, a, b, p); if (p >= 1) sync.push([a, b, p]); }; // no fast flashing of large areas
  base(hl2, { o: 0 });
  extra.push((t) => { const q = sync.find((x) => t >= x[0] && t < x[1]); hl2.style.opacity = q ? 1 : 0; hl2.style.visibility = q ? "visible" : "hidden"; if (q) hl2.style.top = 84 + ((((t - q[0]) % q[2]) + 1e-6 < q[2] / 2) ? 5 : 7) * 56 + 5 + "px"; });
  let runEnd;
  cap({ ja: "<b>緑のLED</b>が、1秒に1回点滅します。", en: "The <b>green LED</b> blinks once a second." }, (t) => { ring(bd.g, bd.lamp.x, bd.lamp.y, 82, t + 0.8, t + 4); return t + 4.4; });
  cap({ ja: "このLEDは、<b>LOW</b>で点いて、<b>HIGH</b>で消えます。<br><b>delay</b>は、待つ時間です。500で0.5秒待ちます。", en: "This LED is on at <b>LOW</b> and off at <b>HIGH</b>.<br><b>delay</b> is how long to wait: 500 means half a second." }, null, 7);
  cap({ ja: "では、<b>500</b>を<b>100</b>に変えて、もう一度書き込んでみましょう。", en: "Now change <b>500</b> to <b>100</b> and upload it again." }, (t) => {
    runEnd = t + 3.2; setHTML(lines, t + 0.8, big(500, true)); setHTML(lines, t + 2.0, big(100, true)); sfx(t + 2.0, "key");
    const u = el(s, "card abs", { left: 700, top: 610, width: 440, height: 110 }); 
    el(u, "", { left: 24, top: 18, width: 74, height: 74, borderRadius: "50%", background: "#7fcbcd" }, '<svg width="74" height="74" fill="none"><path d="M20 37h33m-13-13l13 13-13 13" stroke="#004f54" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/></svg>');
    el(u, "", { left: 120, top: 0, lineHeight: "110px", fontSize: 40, fontWeight: 800, whiteSpace: "nowrap" }, "Upload");
    base(u, { o: 0, s: 1 }); show(u, t + 2.4); anim(u, { s: 0.92 }, t + 3.1, 0.1); anim(u, { s: 1 }, t + 3.2, 0.15); sfx(t + 3.1, "click"); hide(u, t + 4.2);
    return t + 4.6;
  });
  run(t0, runEnd, 1);
  const fast = T;
  cap({ ja: "点滅が<b>速く</b>なりました！", en: "It blinks <b>faster</b>!" }, (t) => { sfx(t, "done"); return t + 3.4; });
  run(fast, T, 0.2);
  leave(s);
  const s2 = scene(); enter(s2);
  cap({ ja: "光るLEDの場所は、ボードごとに違います。<br>ほかの小さな緑や赤は、<b>電源とMCU-Link</b>のものです。", en: "The LED is in a different place on each board. The other<br>small green and red ones belong to <b>power and MCU-Link</b>." }, (t) => {
    const e = t + 7;
    ["A153", "A156", "N947", "N236", "C444"].forEach((n, i) => {
      const b = board(s2, n, 105 + i * 360, 116, 5.4), q = glow(b, b.lamp, 105, ...GREEN), p = plug(b); base(p, { y: 0 }); lights(b, t - 9);
      blink(q, t - 0.3, e + 0.5, 1); ring(b.g, b.lamp.x, b.lamp.y, 52, t + 0.4 + i * 0.15, e);
      el(s2, "ctr lab", { left: 105 + i * 360 - 30, top: 752, width: 347, fontSize: 31 }, "FRDM-MCX" + n);
    });
    return e;
  });
  leave(s2);
}
// ================================================================ 4: text
divider(3, { ja: "ボードからパソコンへ文字を送ります", en: "The board sends text to your computer" });
{
  setHTML(codeEl, T - 0.4, codeHTML(BLINK(100, ON, OFF)));
  anim(cam, { x: 960 - 780 * 0.9, y: 405 - 430 * 0.9, s: 0.9 }, T - 0.4, 0); anim(ptr, { x: 640, y: 420 }, T - 0.4, 0); show(ideScene, T - 0.2, 0.4);
  hide(panel, T - 0.4, 0);
  let boot; // the sketch counts from here, whether or not anyone is looking
  cap({ ja: "スケッチを<b>全部</b>消して、チュートリアルの<br><b>4節のスケッチ</b>を貼り付けます。", en: "Delete the <b>whole</b> sketch, and paste<br>the <b>sketch in section 4</b> of the tutorial." }, (t) => {
    source(4, t, t + 4.6, 700);
    camTo(560, 330, 1.3, t, 0.8);
    keys(`${K("Ctrl")}+${K("A")}<span style="margin:0 14px;color:#00797f">→</span>${K("Ctrl")}+${K("V")}<span style="font-weight:600;font-size:28px;margin-left:20px;line-height:1.3">Mac:<br>${"⌘A → ⌘V"}</span>`, t + 0.3, t + 3.6, 1300, 40);
    setHTML(codeEl, t + 1.2, codeHTML(BLINK(100, ON, OFF), true)); sfx(t + 1.2, "key"); setHTML(codeEl, t + 2.6, codeHTML(HELLO)); sfx(t + 2.6, "key");
    return t + 4.6;
  });
  cap({ ja: "LEDのときと同じように、<b>右向きの矢印</b>で書き込みます。", en: "Upload it with the <b>right arrow</b>, as before." }, (t) => {
    camTo(780, 430, 0.93, t, 0.8); mark(66, 72, 56, 56, t + 0.5, t + 1.9);
    let u = clickAt(UP, t + 0.5, 1.0); const z = uploading(u, 2.4); boot = z - 0.2;
    mark(1122, 748, 426, 74, z + 0.2, z + 1.6);
    return z + 1.8;
  });
  let mt;
  cap({ ja: "終わったら、<b>右上の端</b>のボタンを押します。<br>下に、<b>シリアルモニタ</b>が開きます。", en: "When it is done, press the button at the <b>top right corner</b>.<br>The <b>Serial Monitor</b> opens at the bottom." }, (t) => {
    camTo(1250, 260, 1.5, t, 0.9); mark(1492, 74, 60, 52, t + 0.8, t + 3.2, L({ ja: "ここ", en: "Here" }), "corner", 36);
    mt = clickAt(MON, t + 1.0, 1.1); hide(outBars, mt + 0.05, 0); show(mon, mt + 0.05, 0.1); show(tabMon, mt + 0.05, 0.1); anim(tabLine, { x: 86, w: 118 }, mt + 0.05, 0);
    camTo(780, 430, 0.93, mt + 0.8, 0.9);
    return mt + 3.4;
  });
  // What the monitor shows, second by second. At 9600 baud each line sent at 115200 arrives as a single
  // wrong byte. Changing the speed does not clear the text, so the first good line follows on the same line.
  setHTML(baud, -1, "9600 baud       ▾"); setHTML(monText, -1, "");
  const log = [""], tick = (t, text, nl) => {
    log[log.length - 1] += text; if (nl) log.push("");
    const v = log.filter((x) => x).slice(-8);
    setHTML(monText, t, v.map((x, i) => `<div style="top:${i * 28}px;font-size:20px">${x}</div>`).join(""));
  };
  let next = 0; // the number of the next line
  const run = (until, good, sound) => { for (; boot + next < until; next++) if (boot + next > mt + 0.3) { tick(boot + next, good ? (next ? `Hello! ${next}` : '<span style="position:static;background:#ffdf5c;padding:2px 6px;margin-left:-6px;border-radius:4px">Hello! 0</span>') : "�", good); if (sound) sfx(boot + next, "tick"); } };
  cap({ ja: "おや？ <b>Hello!</b> と出るはずが、<b>読めない文字</b>が並んでいます。", en: "Hmm. It should say <b>Hello!</b>, but these characters are <b>unreadable</b>." }, (t) => {
    camTo(420, 560, 1.45, t, 0.9);
    mark(SIDE + 8, PY + 98, 190, 46, t + 1.2, t + 5.4, L({ ja: "文字化け", en: "Garbled" }));
    return t + 5.6;
  });
  cap({ ja: "原因は、<b>速度の違い</b>です。スケッチは <b>115200</b>、<br>モニタは <b>9600</b> になっています。", en: "The <b>speeds</b> are different: the sketch uses <b>115200</b>,<br>and the monitor is set to <b>9600</b>." }, (t) => {
    camTo(780, 430, 0.93, t, 0.9);
    mark(SIDE + 60, 270, 290, 34, t + 0.9, t + 6.4, "115200", "right", 34); mark(SIDE + 1290, PY + 44, 198, 46, t + 2.2, t + 6.4, "9600", "above", 34);
    return t + 6.6;
  });
  let bt;
  cap({ ja: "右端の欄で <b>115200 baud</b> を選びます。<br>何も出ないときも、ここを確かめてください。", en: "Choose <b>115200 baud</b> in the box at the right.<br>Check it too when nothing appears at all." }, (t) => {
    camTo(1200, 560, 1.45, t, 0.9);
    let u = clickAt(BAUD, t + 1.0, 0.9); show(baudList, u + 0.05, 0.1); bt = clickAt(BAUD2, u + 0.6, 0.8);
    const b2 = baudList.children[2]; setCls(b2, "hot", -1, false); setCls(b2, "hot", bt - 0.3, true);
    hide(baudList, bt + 0.15, 0.1); setHTML(baud, bt + 0.15, "115200 baud    ▾"); mark(SIDE + 1290, PY + 44, 198, 46, bt + 0.3, bt + 1.2);
    return bt + 1.3;
  });
  run(bt + 0.15, false); hide(ptr, T, 0.2);
  const gone = boot + next + 8; // when the garbled line scrolls out
  cap({ ja: "<b>読める</b>ようになりました！<br>前の文字化けは<b>残りますが</b>、そのままで大丈夫です。", en: "Now you can <b>read</b> it!<br>The garbled part <b>stays</b>, but you can ignore it." }, (t) => {
    camTo(420, 560, 1.45, t - 0.2, 0.8);
    mark(SIDE + 8, PY + 98, 480, 40, t + 0.7, gone - 0.3, L({ ja: "前の文字化け", en: "Left from before" }));
    return t + 5.4;
  });
  cap({ ja: "1秒ごとに1行ずつ増えます。数字が途中からなのは、<br>モニタを開く前から<b>動いていた</b>ためです。", en: "A new line appears every second. The numbers do not<br>start at 0, because the sketch was <b>already running</b>." });
  run(T + 1, true, true);
  cap({ ja: "<b>最初から</b>見たいときは、ボードの <b>SW1（RESET）</b>を押します。<br>スケッチが、はじめから動き直します。", en: "To see it <b>from the beginning</b>, press <b>SW1 (RESET)</b> on the board.<br>The sketch starts over." }, (t) => {
    const c = el(front, "card abs", { left: 1270, top: 60, width: 520, height: 650 }), b = board(c, "A153", 110, 90, 5.6);
    base(plug(b), { y: 0 }); lights(b, -9); c.style.overflow = "hidden"; base(c, { o: 0, x: 60 }); anim(c, { o: 1, x: 0 }, t, 0.4, "out");
    const sw = b.at(...b.b.buttons.SW1), press = t + 2.8;
    ring(b.g, sw.x, sw.y, 40, t + 0.7, t + 12);
    const g = el(front, "tag", { left: 1010, top: 172, height: 74, fontSize: 40 }, "SW1 (RESET)"); base(g, { o: 0 }); show(g, t + 0.7);
    const f = el(b.g, "", { left: sw.x - 30, top: sw.y - 30, width: 60, height: 60, borderRadius: "50%", background: "rgba(255,138,0,.75)" });
    base(f, { o: 0, s: 1.6 }); anim(f, { o: 1, s: 1 }, press - 0.3, 0.3); hide(f, press + 0.35, 0.2); sfx(press, "click");
    run(press, true, true); boot = press + 0.4; next = 0; run(press + 5.6, true, true);
    hide(c, press + 5.4, 0.2); hide(g, press + 5.4, 0.2);
    return press + 5.6;
  });
  hide(ideScene, T, 0.3); hide(ptr, T, 0.3);
}
// ================================================================ closing
{
  chapters.push([T, L({ ja: "このあと", en: "What next" })]);
  chips.forEach((c) => { setCls(c, "on", T, false); setCls(c, "done", T, true); });
  const s = scene(); enter(s);
  const bd = board(s, "A153", 1330, 70, 7.6), g = glow(bd, bd.lamp, 165, ...GREEN); base(plug(bd), { y: 0 }); lights(bd, T - 9);
  const t0 = T;
  const a = el(s, "h1", { left: 130, top: 110, fontSize: 84, whiteSpace: "nowrap", color: "#00797f" }, L({ ja: "できました！", en: "You did it!" }));
  base(a, { s: 0.7 }); a.style.transformOrigin = "left center"; anim(a, { s: 1 }, T, 0.5, "back"); sfx(T + 0.1, "done");
  const rows = [];
  const row = (i, x, y, t) => { const r = el(s, "card abs", { left: 130, top: 268 + i * 150, width: 1080, height: 126 }); el(r, "", { left: 40, top: 0, lineHeight: "126px", fontSize: 40, fontWeight: 700, whiteSpace: "nowrap" }, L(x)); base(r, { o: 0, x: 40 }); anim(r, { o: 1, x: 0 }, t, 0.4, "out"); rows.push(r); };
  cap({ ja: "これで準備は完了です。お疲れさまでした！", en: "Your board is ready. Well done!" }, null, 3.6);
  row(0, { ja: "ボタンで光らせる・温度を測る", en: "Use the buttons, measure the temperature" }, 0, T + 0.3); row(1, { ja: "いろいろな作例とライブラリ", en: "More example sketches and libraries" }, 0, T + 0.9); row(2, { ja: "困ったときの直し方", en: "What to do when something goes wrong" }, 0, T + 1.5);
  cap({ ja: "続きも、<b>チュートリアル</b>にあります。", en: "There is more in the <b>tutorial</b>." }, (t) => { source(0, t, t + 5, 712); return t + 5; });
  const w = el(s, "tag", { left: 130, top: 268, width: 1080, height: 426, borderRadius: 22, fontSize: JA ? 62 : 56, justifyContent: "center", lineHeight: "1.5", textAlign: "center" }, `<span>${L({ ja: "ピンは <b>3.3V</b><br>5Vの信号はつながない", en: "The pins are <b>3.3 V</b><br>Do not connect 5 V signals" })}</span>`);
  rows.forEach((r) => hide(r, T, 0.15)); base(w, { o: 0 }); show(w, T + 0.2);
  cap({ ja: "部品をつなぐときは、1つだけ注意。ピンは<b>3.3V</b>です。<br><b>5Vの信号</b>は、つながないでください。", en: "One warning before you wire anything: the pins are <b>3.3 V</b>.<br>Never connect a <b>5 V signal</b>." }, null, 6);
  hide(w, T); 
  cap({ ja: "それでは、楽しんでください！", en: "Have fun!" }, null, 3.4);
  blink(g, t0, T + 1, 1);
}
const TOTAL = T + 0.3;
const black = el(document.body, "", { position: "absolute", left: 0, top: 0, width: 1920, height: 1080, background: "#0d3438", zIndex: 9 });
base(black, { o: 1 }); anim(black, { o: 0 }, 0, 0.4, "lin"); anim(black, { o: 1 }, TOTAL - 0.6, 0.5, "lin");
window.INFO = () => JSON.stringify({ total: TOTAL, sounds, captions, chapters });
// Opened in a browser, it plays; ?t=12.5 shows one moment
const q = new URLSearchParams(location.search);
if (!q.has("render")) {
  const t0 = performance.now(), from = +(q.get("t") || 0);
  if (q.has("t") && !q.has("play")) seek(from); else (function f() { seek(Math.min(TOTAL, from + (performance.now() - t0) / 1000)); requestAnimationFrame(f); })();
}
