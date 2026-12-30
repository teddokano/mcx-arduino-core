// The short of MCX Playground (docs/play/): start with no board. 44 seconds.
// The page in the window is the real one, in a frame: its own simulator runs the sketches, stepped by the time of the video.
// Every act starts the page afresh with the same random numbers, so that any frame can be drawn on its own.
const ALL_DONE = MISSIONS.map((m) => m.id).filter((x) => x !== "reaction"), // all but one that is not shown: no cheers, and no "all done"
  CSS_W = 430, WIN = { x: 60, y: 470, w: 960, h: 1030, bar: 76 }, SCALE = WIN.w / CSS_W;
const acts = []; // { t0, t1, mission, done, pre, scroll(t, top), events: [[seconds, code], ...], each(seconds) }
const win = el(front, "card abs", { left: 0, top: 0, width: WIN.w, height: WIN.h, overflow: "hidden", boxShadow: "0 18px 60px rgba(0,20,20,.45)", transformOrigin: "0 0" });
const at = (o, t, d = 0, e = "io") => anim(win, o, t, d, e);
base(win, { x: WIN.x, y: WIN.y, s: 1, o: 1 });
const view = el(win, "abs", { left: 0, top: WIN.bar, width: WIN.w, height: WIN.h - WIN.bar, overflow: "hidden" });
const page = document.createElement("iframe");
Object.assign(page.style, { position: "absolute", left: 0, top: 0, border: 0, width: CSS_W + "px", height: (WIN.h - WIN.bar) / SCALE + "px", transformOrigin: "0 0", transform: `scale(${SCALE})` });
page.src = `../docs/play/index.html?lang=${LANG}`; view.appendChild(page);
el(win, "", { left: 0, top: 0, width: WIN.w, height: WIN.bar, background: "#41606a" });
["#f2766b", "#f5bf4f", "#61c454"].forEach((c, i) => el(win, "", { left: 26 + i * 36, top: 26, width: 24, height: 24, borderRadius: "50%", background: c }));
el(win, "", { left: 146, top: 13, width: 780, height: 50, background: "#fff", borderRadius: "25px", lineHeight: "50px", textAlign: "center", fontSize: 27, fontWeight: 600, color: "#334", whiteSpace: "nowrap" }, "🔒 " + PLAY);

let P = null, now = null; // the page's window, and the act it is in
window.WAIT = true;
page.onload = () => {
  P = page.contentWindow;
  P.eval(`requestAnimationFrame = () => 0; setTimeout = () => 0; audioOn = () => {}; Element.prototype.scrollIntoView = () => {};
  window.V = {
    begin(act) {
      let seed = 7; Math.random = () => (seed = (seed * 48271) % 2147483647) / 2147483647;
      localStorage.clear(); done = new Set(act.done); plotting = false; board.eeprom.fill(255); board.temp = 25; fingerDown = false; myBoard = "A153"; ["sw2", "sw3", "finger"].forEach((k) => hold(k, false)); game.best = 0;
      $("cheer").replaceChildren(); $("text").style.height = ""; choose(MISSIONS.find((m) => m.id === act.mission)); setKnob(512); this.n = 0; this.cheer = -1; this.left = [...(act.events || [])];
    },
    to(n, act) { // 60 steps a second
      while (this.n < n) {
        while (this.left.length && this.left[0][0] * 60 <= this.n + .001) (0, eval)(this.left.shift()[1]);
        if (act.each) act.each(this.n / 60, board, setKnob); if (act.auto) hold("sw2", game.near());
        advance(1000 / 60); if (this.cheer < 0 && $("cheer").firstChild) this.cheer = this.n; this.n++;
      }
      beat = this.n * .04; dirty = true; draw(); $("text").scrollTop = 1e6; if (mission.game) game.draw();
      if (this.cheer >= 0) document.getAnimations().forEach((a) => { a.pause(); a.currentTime = (this.n - this.cheer) * 1000 / 60; });
    } }`);
  P.requestAnimationFrame = () => 0;
  setTimeout(() => { window.WAIT = false; }, 100); // the page's last own frame is over by then
};
const top_ = (id) => P.document.getElementById(id).getBoundingClientRect().top + P.scrollY;
extra.push((t) => {
  if (!P || window.WAIT) return;
  const a = acts.findLast((q) => t >= q.t0 - 1e-6) || acts[0], n = Math.max(0, Math.round((Math.min(t, a.t1) - a.t0 + (a.pre || 0)) * 60));
  if (a !== now || n < P.V.n) { now = a; P.V.begin(a); }
  P.V.to(n, a); P.scrollTo(0, a.scroll(t - a.t0));
});
const act = (t0, d, mission, o) => acts.push({ t0, t1: t0 + d, mission, done: ALL_DONE, scroll: () => top_("benchBox") - 8, ...o });
const code = (from, to) => `$("code").value = $("code").value.replace(${JSON.stringify(from)}, ${JSON.stringify(to)}); $("code").oninput();`, RUN = `$("run").onclick();`;
const answered = `$("code").value = mission.answer(mission.sketch); $("code").oninput(); ${RUN}`;
// A finger on something of the page
function tap(id, t, hold = 0.25) {
  const e = el(view, "", { left: 0, top: 0, width: 110, height: 110, borderRadius: "50%", background: "rgba(255,138,0,.45)", border: "7px solid #ff8a00" });
  extra.push((x) => { const u = x - t, on = u > -0.35 && u < hold; e.style.visibility = on && P ? "visible" : "hidden"; if (!on || !P) return; const r = P.document.getElementById(id).getBoundingClientRect(), s = u < 0 ? 1 + ease.io(-u / 0.35) * 0.8 : 0.85; e.style.transform = `translate(${(r.left + r.width / 2) * SCALE - 55}px,${(r.top + r.height / 2) * SCALE - 55}px) scale(${s})`; e.style.opacity = u < 0 ? 1 + u / 0.35 : 1; });
  sfx(t, "click");
}
// A mark round some letters of the sketch: line and column from 0
function mark(line, col, len, t0, t1, color = "#e8332a") {
  const e = el(view, "", { left: 0, top: 0, height: 21 * SCALE + 12, width: len * 8.43 * SCALE + 18, border: `6px solid ${color}`, borderRadius: "12px" });
  extra.push((x) => { const on = x >= t0 && x < t1 && P; e.style.visibility = on ? "visible" : "hidden"; if (!on) return; const r = P.document.getElementById("paint").getBoundingClientRect(); e.style.transform = `translate(${(r.left + col * 8.43) * SCALE - 9}px,${(r.top + 11.2 + line * 21) * SCALE - 6}px)`; });
}
const slide = (list) => { const f = (t) => { let v = list[0][1](); for (let i = 1; i < list.length; i++) { const [a, d, g] = [list[i][0], list[i][2], list[i][1]]; if (t >= a) v = t < a + d ? v + (g() - v) * ease.io((t - a) / d) : g(); } return v; }; return f; };
const small = (s, o) => words(s, o, 190, 58, 0, { color: "#c9f0ea" }), title = (s, o) => words(s, o, 275, 112, 0);

// ================================================================ hook
part(2, DARK, (s, t) => {
  words(s, { ja: "ボードがなくても、", en: "No board?" }, 185, JA ? 92 : 112, 0);
  words(s, { ja: "<b>もう始められる。</b>", en: "<b>Start anyway.</b>" }, 300, JA ? 122 : 128, t + 0.6); sfx(t + 0.6, "step");
  act(t, 4, "blink", { pre: 1.1, done: [], events: [[0, code("500", "250") + code("500", "250") + RUN]], scroll: slide([[0, () => top_("benchBox") - 8], [2.2, () => 0, 0.7]]) });
  words(s, { ja: "ブラウザーの中のボードは、シミュレーションです", en: "The board in the browser is a simulation" }, 1545, 36, 0, { fontWeight: 600, color: "#9fc6c0" });
});
// ================================================================ change, run, see
part(4, LIGHT, (s, t) => {
  const a = words(s, { ja: "数字を変えて、<br><b>動かす</b>", en: "Change a number,<br><b>press Run</b>" }, 175, 108, 0, ink, "big dark"); hide(a, t + 3.85, 0.1);
  words(s, { ja: "ボードが、<br><b>その場で変わる</b>", en: "The board<br><b>changes at once</b>" }, 175, 108, t + 3.95, ink, "big dark");
  act(t, 8, "blink", { pre: 1, done: [], events: [[0, RUN], [2.2, code("500", "100")], [3, code("500", "100")], [4.3, RUN]], scroll: slide([[0, () => top_("editor") - 6], [3.5, () => top_("benchBox") - 8, 0.45]]) });
  mark(6, 8, 3, t + 0.5, t + 1.7); mark(8, 8, 3, t + 1.7, t + 2.6); [1.2, 2].forEach((d) => sfx(t + d, "key")); tap("run", t + 3.3); sfx(t + 4.7, "done");
});
// ================================================================ what to play with
part(1, TEAL, (s, t) => { small(s, { ja: "たとえば", en: "For example" }); title(s, { ja: "色をまぜる", en: "Mix colors" });
  act(t, 2, "colors", { events: [[0, RUN], [0.8, answered]] }); sfx(t, "tick"); sfx(t + 0.8, "pop"); });
part(1, DARK, (s, t) => { small(s, { ja: "つまみを回して", en: "Turn a knob" }); title(s, { ja: "明るさを変える", en: "Dim an LED" });
  const k = track([[0, 60], [0.9, 1000], [1.9, 120]]); act(t, 2, "dimmer", { events: [[0, RUN]], each: (x, b, set) => set(Math.round(k(x))) }); sfx(t, "tick"); });
const TUNE = T;
part(1, TEAL, (s, t) => { small(s, { ja: "ブザーで", en: "With a buzzer" }); title(s, { ja: "音を鳴らす", en: "Play a tune" });
  act(t, 2, "melody", { events: [[0, answered]] }); [262, 294, 330].forEach((f, i) => sounds.push([+(t + i * 0.4).toFixed(3), ["square", f, 0.3, 0.06]])); });
part(2, DARK, (s, t) => { small(s, { ja: "指を当てると、赤く光る", en: "A finger makes it glow red" }); title(s, { ja: "温度の警報", en: "A heat alarm" });
  act(t, 4, "temperature", { pre: 0.6, events: [[0, answered + `$("text").style.height = "5.2rem";`], [1, `hold("finger", true)`], [3.6, `hold("finger", false)`]], scroll: () => top_("monitor") - 238 }); tap("finger", t + 0.4, 2.6); });
part(2, TEAL, (s, t) => { small(s, { ja: "ボタンで跳ぶ", en: "Jump with the button" }); title(s, { ja: "ゲームも作れる", en: "Even a game" });
  act(t, 4, "game", { pre: 9.2, done: [], auto: true, events: [[0, RUN]] }); sfx(t, "tick"); });
// ================================================================ mistakes
part(2, LIGHT, (s, t) => {
  words(s, { ja: "まちがえても、<br><b>教えてくれる</b>", en: "A mistake?<br><b>It tells you.</b>" }, 175, 108, 0, ink, "big dark");
  act(t, 4, "blink", { events: [[0, code("digitalWrite", "digitalWrit")], [0.9, RUN]], scroll: slide([[0, () => top_("editor") - 6], [0.95, () => top_("error") + P.document.getElementById("error").offsetHeight - P.innerHeight + 8, 0.3]]) });
  tap("run", t + 0.8); mark(5, 2, 11, t + 1, t + 4); sfx(t + 0.9, "step");
});
// ================================================================ the missions
part(2, DARK, (s, t) => {
  hide(win, t, 0.01);
  words(s, { ja: "全部で<b>12</b>の<br>ミッション", en: "<b>Twelve</b> small<br>missions" }, 175, 112, 0);
  MISSIONS.forEach((m, i) => { const c = box(s, 60 + (i % 3) * 325, 490 + Math.floor(i / 3) * 250, 310, 232); el(c, "ctr", { left: 0, top: 22, width: 310, fontSize: 88, lineHeight: "104px" }, m.icon); el(c, "ctr", { left: 0, top: 128, width: 310, height: 90, padding: "0 12px", fontSize: 31, fontWeight: 700, lineHeight: "1.25", display: "flex", alignItems: "center", justifyContent: "center" }, L(m.title));
    const v = el(c, "ctr", { left: 252, top: 12, width: 46, height: 46, borderRadius: "50%", background: "#1f9d45", color: "#fff", fontSize: 30, fontWeight: 800, lineHeight: "46px" }, "✓"); pop(c, t + 0.05 + i * 0.0625, i % 2 ? null : "tick"); pop(v, t + 1.5 + i * 0.125, i % 2 ? null : "tick"); });
});
// ================================================================ a real board
part(2, TEAL, (s, t) => {
  show(win, t - 0.01, 0.01);
  words(s, { ja: "同じスケッチが、<br><b>本物のボード</b>でも", en: "The same sketch, on<br><b>a real board</b>" }, 175, JA ? 104 : 100, 0);
  act(t, 4, "blink", { events: [[0, code("500", "100") + code("500", "100")], [1, `flash($("copy"), L(T.copied))`]], scroll: () => top_("editor") - 6 }); tap("copy", t + 0.95);
  const k = 7.4, b = board(front, "A153", (1080 - 53.34 * k) / 2, 800, k), g = glow(b, b.lamp, 160, ...GREEN); lights(b, -9); base(b.g, { y: 1200 }); anim(b.g, { y: 0 }, t + 1.7, 0.5, "out"); anim(b.g, { y: 1200 }, t + 4, 0); blink(g, t + 2.2, t + 4, 0.2); sfx(t + 1.7, "plug"); sfx(t + 2.2, "done");
  at({ o: 0.35 }, t + 1.7, 0.4);
});
// ================================================================ closing
part(3, DARK, (s, t) => {
  words(s, { ja: "今すぐ、<br><b>ブラウザーで。</b>", en: "Now, in<br><b>your browser.</b>" }, 175, JA ? 118 : 122, 0);
  at({ s: 0.48, x: 60, y: 560, o: 1 }, t - 0.001, 0); const c = box(s, 560, 585, 440, 440, { borderRadius: "28px" }); qr(c, 38.5, 38.5, 11, "play");
  const k = track([[0, 60], [1.5, 1000], [3, 100], [4.5, 1000], [6, 300]]); act(t, 7, "dimmer", { events: [[0, RUN]], each: (x, b, set) => set(Math.round(k(x))) });
  const f = box(s, 60, 1135, 960, 176, { borderRadius: "40px" }); el(f, "ctr", { left: 0, top: 14, width: 960, fontSize: 60, fontWeight: 800, lineHeight: "74px", color: "#00797f" }, "teddokano.github.io/<br>mcx-arduino-core/play"); pop(f, t + 0.5);
  words(s, { ja: "無料・登録なし。スマホでもOK", en: "Free, no sign-up. Phones too" }, 1335, 60, t + 1.2, { color: "#ffd34d" });
  words(s, { ja: "FRDM-MCXA153をまねたシミュレーションです。<br>ArduinoやNXPの製品ではありません。", en: "It simulates FRDM-MCXA153.<br>Not a product of Arduino or NXP." }, 1435, 32, 0, { fontWeight: 600, color: "#9fc6c0", lineHeight: "1.45" });
}, true);
music((t) => t >= TUNE && t < TUNE + BAR);
