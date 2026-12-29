// The end of every video, after its story
const TOTAL = T + 0.3;
const black = el(document.body, "", { position: "absolute", left: 0, top: 0, width: WIDTH, height: HEIGHT, background: "#0d3438", zIndex: 9 });
base(black, { o: TALL ? 0 : 1 }); anim(black, { o: 0 }, 0, 0.4, "lin"); if (!TALL) anim(black, { o: 1 }, TOTAL - 0.6, 0.5, "lin");
window.INFO = () => JSON.stringify({ total: TOTAL, sounds, captions, chapters, loops });
// Opened in a browser, it plays; ?t=12.5 shows one moment
const q = new URLSearchParams(location.search);
if (!q.has("render")) {
  const t0 = performance.now(), from = +(q.get("t") || 0);
  if (q.has("t") && !q.has("play")) seek(from); else (function f() { seek(Math.min(TOTAL, from + (performance.now() - t0) / 1000)); requestAnimationFrame(f); })();
}
