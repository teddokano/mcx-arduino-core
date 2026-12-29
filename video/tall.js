// What the upright videos (1080 x 1920, for a phone) are told with: big words, and parts that change on the beat.
// The apps draw their buttons over the right edge and the lowest quarter, so what matters stays inside x 60-1000, y 170-1480.
const BAR = 2; // seconds: four beats
const DARK = "linear-gradient(160deg,#0d3438,#06494d)", TEAL = "linear-gradient(160deg,#00797f,#00a08a)", LIGHT = "#e9f1f1", MONO = "Menlo,monospace";
function part(bars, bg, body, last) { // a cut on the beat; the next one covers it
  const s = scene(), t = T; el(s, "", { left: 0, top: 0, width: 1080, height: 1920, background: bg });
  anim(s, { o: 1 }, t - 0.02, 0.01); T += bars * BAR; body(s, t); if (!last) hide(s, T - 0.02, 0.01);
}
const words = (s, o, y, size, t, css = {}, cls = "big") => { const e = el(s, cls, { top: y, fontSize: size, color: "#fff", ...css }, L(o)); if (t > 0) { base(e, { o: 0, y: 50 }); anim(e, { o: 1, y: 0 }, t, 0.35, "out"); } return e; };
const ink = { color: "#12302f" };
const pop = (e, t, sound = "pop") => { base(e, { o: 0, s: 0.7 }); anim(e, { o: 1, s: 1 }, t, 0.35, "back"); if (sound) sfx(t, sound); };
const box = (s, x, y, w, h, css = {}) => el(s, "card abs", { left: x, top: y, width: w, height: h, overflow: "hidden", ...css });
// 120 beats a minute: a kick on every beat, a hat between them, and four chords. Call it at the end; quiet(t): no tune then
function music(quiet = () => false) {
  const chords = [[261.6, 329.6, 392], [220, 261.6, 329.6], [174.6, 220, 349.2], [196, 246.9, 392]], note = (t, f, d, v) => sounds.push([+t.toFixed(3), ["soft", f, d, v]]);
  for (let i = 0; i * .25 < T - .5; i++) {
    const t = i * .25, c = chords[Math.floor(t / BAR) % 4]; sfx(t, i % 2 ? "hat" : "kick");
    if (!quiet(t)) note(t, c[[0, 1, 2, 1, 0, 2, 1, 2][i % 8]] * 2, .3, .05); if (i % 4 === 0) note(t, c[0] / 2, .8, .1);
  }
}
