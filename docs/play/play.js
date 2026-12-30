// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT
// The page: missions on the left, the simulated board (or a real one, through Web Serial) on the right.
"use strict";
const query = new URLSearchParams(location.search), $ = (id) => document.getElementById(id);
const store = { get: (k, d) => { try { return JSON.parse(localStorage.getItem("mcx-play-" + k)) ?? d; } catch { return d; } }, set: (k, v) => { try { localStorage.setItem("mcx-play-" + k, JSON.stringify(v)); } catch { /* private browsing */ } } };
let lang = query.get("lang") || store.get("lang", (navigator.language || "en").startsWith("ja") ? "ja" : "en");
const L = (o) => o[lang] ?? o.en, REPO = "https://github.com/teddokano/mcx-arduino-core/blob/main/";
const T = {
  sub: { en: "try programming an FRDM board, without having one", ja: "ボードがなくても、FRDMボードのプログラミングを試せます" }, stamps: { en: "Missions", ja: "ミッション" }, other: { en: "日本語", ja: "English" }, sound: { en: "Sound", ja: "音" },
  run: { en: "▶ Run", ja: "▶ 動かす" }, stop: { en: "■ Stop", ja: "■ 止める" }, restore: { en: "↺ Start over", ja: "↺ はじめに戻す" }, copy: { en: "⧉ Copy for my board", ja: "⧉ 本物のボード用にコピー" }, copied: { en: "✓ Copied", ja: "✓ コピーしました" },
  todo: { en: "Mission", ja: "ミッション" }, hint: { en: "A hint", ja: "ヒントを見る" }, more: { en: "Read more", ja: "くわしく" }, knob: { en: "Knob", ja: "つまみ" }, finger: { en: "👉 Finger on the sensor", ja: "👉 センサーに指を当てる" },
  text: { en: "Serial Monitor", ja: "シリアルモニタ" }, plot: { en: "Plotter", ja: "プロッタ" }, connect: { en: "🔌 Use my real board", ja: "🔌 本物のボードをつなぐ" }, disconnect: { en: "🔌 Disconnect", ja: "🔌 切り離す" }, send: { en: "Send", ja: "送る" }, type: { en: "Send text to the board", ja: "ボードへ送る文字" },
  done: { en: "Mission complete!", ja: "ミッション クリア！" }, all: { en: "All twelve!\nNow make something of your own.", ja: "全部クリア！\nつぎは、自分だけの作品を作ろう！" },
  noSerial: { en: "This browser can't open a serial port. Use Chrome or Edge on a computer.", ja: "このブラウザーでは、ボードとつなげません。パソコンのChromeかEdgeで開いてください。" },
  serialFail: { en: "The port could not be opened. Close the Arduino IDE's Serial Monitor, then try again.", ja: "ポートを開けませんでした。Arduino IDEのシリアルモニタを閉じてから、もう一度試してください。" },
  connected: { en: "[connected to your board]", ja: "［本物のボードにつながりました］" }, gone: { en: "[disconnected]", ja: "［切り離しました］" },
  realTitle: { en: "On a real board", ja: "本物のボードで動かす" },
  realText: { en: "The same sketches run on a real FRDM board. Pick yours, press <b>Copy for my board</b>, and paste into the Arduino IDE: pins that differ are changed for you. After the upload, <b>Use my real board</b> shows its text here (Chrome or Edge).", ja: "同じスケッチが、本物のFRDMボードでも動きます。ボードを選んで<b>本物のボード用にコピー</b>を押し、Arduino IDEに貼り付けてください。ピンが違うボードでは、その分を直してコピーします。書き込んだあと、<b>本物のボードをつなぐ</b>を押すと、ボードからの文字がこのページに出ます（ChromeかEdge）。" },
  realLabel: { en: "My board:", ja: "使うボード:" }, lacks: { en: "This board has no temperature sensor: skip mission 5, or connect one.", ja: "このボードには温度センサーが載っていません。ミッション5は飛ばすか、センサーをつないでください。" },
  aiTitle: { en: "With an AI as your tutor", ja: "AIに先生になってもらう" }, aiText: { en: "Stuck, or out of missions? Give this to an AI chat. It asks you questions, rather than writing it all for you.", ja: "行き詰まったときや、もっとやりたいときは、これをAIのチャットに渡してみてください。答えを全部書く代わりに、質問しながら教えてくれます。" },
  aiPrompt: { en: "Read https://teddokano.github.io/mcx-arduino-core/llms.txt first. My board is {board}. I am a beginner. Be my tutor: give me one small project at a time, let me try it first, and give hints before answers. Start by asking what I would like to make.", ja: "先に https://teddokano.github.io/mcx-arduino-core/llms.txt を読んでください。ボードは{board}です。私は初心者です。先生になって、小さな課題を1つずつ出してください。まず自分でやってみるので、答えの前にヒントをください。最初に、何を作りたいかを聞いてください。" }, aiCopy: { en: "⧉ Copy", ja: "⧉ コピー" },
  first: { en: `👋 Never written code before? Start with <a href="${REPO}docs/beginner/first_code.md" target="_blank" rel="noopener">Your first code</a>.`, ja: `🔰 コードを書くのが初めてなら、<a href="${REPO}docs/beginner/first_code.ja.md" target="_blank" rel="noopener">はじめてのコード</a>から。` },
  nextTitle: { en: "Next", ja: "このつぎは" },
  nextText: { en: `<a href="${REPO}TUTORIAL.md">Tutorial</a>: set up a real board<br><a href="${REPO}docs/beginner/projects.md">Small projects</a>: a dice, a game for two, a music box<br><a href="${REPO}docs/beginner/parts_and_wiring.md">Boards and parts</a>: what to buy, and how to wire it<br><a href="${REPO}docs/more_sketches.md">More sketches</a>: one for each feature, with wiring<br><a href="${REPO}docs/bundled_libraries.md">Bundled libraries</a>: servos, timers and more`, ja: `<a href="${REPO}TUTORIAL.ja.md">入門チュートリアル</a>: 本物のボードの準備<br><a href="${REPO}docs/beginner/projects.ja.md">小さな作品集</a>: さいころ、早押し対決、音楽箱など<br><a href="${REPO}docs/beginner/parts_and_wiring.ja.md">ボードと部品の選び方</a>: 何を買って、どうつなぐか<br><a href="${REPO}docs/more_sketches.ja.md">作例集</a>: 機能ごとのスケッチと配線<br><a href="${REPO}docs/bundled_libraries.ja.md">同梱ライブラリ</a>: サーボ、タイマーなど` },
  proud: { en: "🏆 All twelve done! Show it off!", ja: "🏆 全ミッション制覇！ 自慢しちゃおう！" }, like: { en: "Having fun? Spread the word!", ja: "おもしろかったら、シェアしてね！" }, post: { en: "Post on X", ja: "Xに投稿する" },
  proudPost: { en: "I completed all twelve missions of MCX Playground! 🎉 It lets you try programming an FRDM board in the browser, without having one.", ja: "MCX Playgroundの12のミッションを、全部クリアしました！🎉 ボードがなくても、FRDMボードのプログラミングをブラウザーで試せます。" },
  likePost: { en: "I tried MCX Playground: programming an FRDM board in the browser, without having one.", ja: "MCX Playgroundで遊んでみました。ボードがなくても、FRDMボードのプログラミングをブラウザーで試せます。" },
  foot: { en: "The board on this page is a simulation of FRDM-MCXA153. It knows what these missions use, not everything a real one does. Nothing you write leaves your browser.", ja: "このページのボードは、FRDM-MCXA153をまねたものです。ミッションに使う機能だけを持っています。書いたスケッチは、このブラウザーの外へは送られません。" },
  counted: { en: `Visits are counted with <a href="https://www.goatcounter.com/help/privacy">GoatCounter</a>, without cookies.`, ja: `ページが開かれた回数を、<a href="https://www.goatcounter.com/help/privacy">GoatCounter</a>で数えています。クッキーは使いません。` },
  how: { en: `<a href="${REPO}docs/play/HOW_IT_WORKS.md">How this page works</a>`, ja: `<a href="${REPO}docs/play/HOW_IT_WORKS.ja.md">このページのしくみ</a>` },
  who: { en: `An independent community project, not a product of Arduino or NXP. Open source under the <a href="${REPO}LICENSE">MIT License</a>.`, ja: `独立したコミュニティのプロジェクトで、ArduinoやNXPの製品ではありません。<a href="${REPO}LICENSE">MITライセンス</a>のオープンソースです。` },
  bench: { en: "A simulated FRDM-MCXA153 with a knob, an LED and a buzzer", ja: "FRDM-MCXA153に、つまみ・LED・ブザーをつないだ図（シミュレーション）" }, score: { en: "in a row", ja: "回連続" }, ouch: { en: "Ouch! Again from 0", ja: "いたっ！ 0からもう一度" }, gameWait: { en: "Press ▶ Run, then SW2 to jump", ja: "▶動かす のあと、SW2でジャンプ" },
  codeLabel: { en: "The sketch", ja: "スケッチ" },
};
const ERR = {
  semicolon: { en: "Is a ; missing at the end of this line?", ja: "この行の最後に ; がないようです。" }, brace: { en: "A { has no } to close it.", ja: "{ を閉じる } が足りません。" }, inner: { en: "{x}() starts inside another function: a } is probably missing above.", ja: "{x}() が、ほかの関数の中で始まっています。上のどこかで } が足りないようです。" }, extra: { en: "There is one } too many.", ja: "} が1つ多いようです。" },
  expected: { en: "Expected {x} here.", ja: "ここに {x} が要ります。" }, expression: { en: "Something is wrong near {x}.", ja: "{x} のあたりが、読み取れません。" }, name: { en: "A name was expected here, not {x}.", ja: "ここには名前が要ります（{x} がありました）。" },
  quote: { en: "A quote (\" or ') is not closed on this line.", ja: "この行の \" が閉じていません。" }, comment: { en: "A /* has no */ to close it.", ja: "/* を閉じる */ がありません。" }, letter: { en: "The character {x} can't be used here.", ja: "{x} という文字は、ここでは使えません。" },
  wide: { en: "The character {x} isn't a plain ASCII one. Type it again with the keyboard in English.", ja: "全角の {x} が入っています。半角で入れ直してください。" }, unknown: { en: "{x} isn't known.", ja: "{x} という名前はありません。" }, twice: { en: "{x} is defined twice. When you paste a sketch, delete the old one first.", ja: "{x} が2回書かれています。貼り付けるときは、先に前のスケッチを全部消してください。" },
  missing: { en: "Every sketch needs {x}().", ja: "スケッチには {x}() が必要です。" }, outside: { en: "{x}(...) is outside setup() and loop(). Move it into one of them.", ja: "{x}(...) が、setup() と loop() の外にあります。どちらかの中に入れてください。" }, type: { en: "This kind of value can't be used here ({x}).", ja: "ここでは使えない種類の値です（{x}）。" },
  text: { en: "Texts in quotes can't be joined with {x} by themselves. Make one a String: String(\"a\") + b", ja: "\" で囲んだ文字どうしは、そのままでは {x} でつなげません。String(\"a\") + b のように書きます。" },
  assign: { en: "Only a variable can be on the left of =. To compare, use ==.", ja: "= の左には変数を書きます。比べるときは == です。" }, constant: { en: "{x} is const: it can't be changed.", ja: "{x} は const なので、変えられません。" }, range: { en: "The position {x} is outside the array. On a real board this would go unnoticed and break something else.", ja: "{x} 番は、配列の外です。本物のボードではエラーにならず、ほかの場所を壊します。" }, count: { en: "{x}() needs more or fewer values in its ( ).", ja: "{x}() の ( ) の中の数が合いません。" },
  zero: { en: "This divides by zero.", ja: "0で割っています。" }, deep: { en: "{x}() calls itself without end.", ja: "{x}() が、自分を呼び続けています。" }, size: { en: "The size of {x} isn't one that can be used.", ja: "{x} の大きさが正しくありません。" }, macro: { en: "#define {x}(...) works on a real board, but not on this page.", ja: "#define {x}(...) は、本物のボードでは使えますが、このページでは動きません。" }, unsupported: { en: "{x} works on a real board, but this page's small simulator doesn't know it.", ja: "{x} は、本物のボードでは使えますが、このページの小さなシミュレーターは知りません。" },
  maybe: { en: "Did you mean {x}?", ja: "{x} のことですか？" }, line: { en: "Line {x}: ", ja: "{x}行目: " },
};
const REAL_ONLY = ["Serial1", "Serial2", "SerialUSB", "SPI", "Ethernet", "Servo", "Wire2", "Keyboard", "Mouse", "SoftwareSerial", "OneWire", "mcxTicker", "MsTimer2", "Timer1", "WDT", "shiftOut", "shiftIn", "pulseIn", "analogReadResolution", "analogWriteResolution", "analogWriteFrequency", "Wire"];

const board = new Board(); let runner = null, mission = MISSIONS[0], resets = 0, before = "", text = "", dirty = true, check = {}, port = null, reader = null, last = 0;
let done = new Set(store.get("done", [])), mute = store.get("mute", false), plotting = false, myBoard = store.get("board", "A153");
if (!REAL[myBoard]) myBoard = "A153";

// ---------------------------------------------------------------- the drawing
const NS = "http://www.w3.org/2000/svg", svg = $("bench"), node = (tag, at, parent = svg) => { const e = document.createElementNS(NS, tag); for (const k in at) e.setAttribute(k, at[k]); parent.appendChild(e); return e; };
const at = (n) => ({ cx: BENCH_AT[n][0], cy: BENCH_AT[n][1] });
node("g", {}).innerHTML = BENCH;
const defs = node("defs", {}), glow = (id, r, g, b) => { defs.insertAdjacentHTML("beforeend", `<radialGradient id="${id}"><stop offset="0" stop-color="#fff"/><stop offset=".25" stop-color="rgb(${r},${g},${b})" stop-opacity=".9"/><stop offset="1" stop-color="rgb(${r},${g},${b})" stop-opacity="0"/></radialGradient>`); };
glow("red", 255, 45, 40); glow("green", 40, 235, 80); glow("blue", 50, 110, 255);
const light = (id, n, r) => { const e = node("circle", { ...at(n), r, fill: `url(#${id})`, opacity: 0, "pointer-events": "none" }); e.style.mixBlendMode = "screen"; return e; };
const lamps = { r: light("red", "rgb", 9), g: light("green", "rgb", 9), b: light("blue", "rgb", 9) }, led = light("red", "led", 11);
const pointer = node("path", { class: "left", d: "M0 0 v-3.3", stroke: "#333", "stroke-width": 1, "stroke-linecap": "round" }), waves = [1, 2, 3].map(() => node("circle", { ...at("buzzer"), class: "right", r: 8, fill: "none", stroke: "#2e8b57", "stroke-width": .7, opacity: 0 }));
const hand = node("circle", { ...at("temp"), r: 4.5, fill: "#f3b48b", opacity: 0, "pointer-events": "none" });
const caps = {};
for (const [n, id] of [["SW2", "sw2"], ["SW3", "sw3"], ["SW1", "reset"]]) { caps[id] = node("circle", { ...at(n), r: 1.9, fill: "#ffd34d", opacity: 0 }); const h = node("circle", { ...at(n), r: 4.6, fill: "transparent", class: "hit" }); holdable(h, id); }
{ const h = node("circle", { ...at("temp"), r: 4, fill: "transparent", class: "hit" }); holdable(h, "finger"); }
{ // drag the knob round
  const h = node("circle", { ...at("knob"), r: 7, fill: "transparent", class: "hit left" });
  const turn = (e) => { const m = svg.getScreenCTM().inverse(), p = new DOMPoint(e.clientX, e.clientY).matrixTransform(m); let a = (Math.atan2(p.x - BENCH_AT.knob[0], BENCH_AT.knob[1] - p.y) * 180) / Math.PI; a = Math.max(-135, Math.min(135, a)); setKnob(Math.round(((a + 135) / 270) * 1023)); };
  h.onpointerdown = (e) => { h.setPointerCapture(e.pointerId); turn(e); h.onpointermove = turn; }; h.onpointerup = h.onpointercancel = () => { h.onpointermove = null; };
}
function setKnob(v) { board.knob = v; $("knob").value = v; }

// ---------------------------------------------------------------- the buttons
let fingerDown = false;
function hold(id, down) {
  if (id === "reset") { if (down) reset(); } else if (id === "finger") fingerDown = down; else board.press(id, down);
  $(id).classList.toggle("down", down); if (caps[id]) caps[id].setAttribute("opacity", down ? 1 : 0);
}
function holdable(e, id) {
  e.addEventListener("pointerdown", (ev) => { ev.preventDefault(); try { e.setPointerCapture(ev.pointerId); } catch { /* a click made by a program */ } audioOn(); hold(id, true); });
  for (const n of ["pointerup", "pointercancel", "lostpointercapture"]) e.addEventListener(n, () => hold(id, false));
}
["sw2", "sw3", "reset", "finger"].forEach((id) => {
  holdable($(id), id);
  $(id).addEventListener("keydown", (e) => { if ((e.key === " " || e.key === "Enter") && !e.repeat) { e.preventDefault(); hold(id, true); } });
  $(id).addEventListener("keyup", (e) => { if (e.key === " " || e.key === "Enter") hold(id, false); }); $(id).addEventListener("blur", () => hold(id, false));
});
const typing = () => ["TEXTAREA", "INPUT", "SELECT"].includes(document.activeElement?.tagName) && document.activeElement.type !== "range";
addEventListener("keydown", (e) => { if (!typing() && !e.repeat && !e.metaKey && !e.ctrlKey && (e.key === "2" || e.key === "3")) hold("sw" + e.key, true); });
addEventListener("keyup", (e) => { if (e.key === "2" || e.key === "3") hold("sw" + e.key, false); }); addEventListener("blur", () => { hold("sw2", false); hold("sw3", false); hold("finger", false); });
$("knob").oninput = (e) => setKnob(+e.target.value);

// ---------------------------------------------------------------- sound
let audio = null, osc, gain;
function audioOn() { if (audio || mute) return; try { audio = new AudioContext(); osc = audio.createOscillator(); gain = audio.createGain(); osc.type = "square"; gain.gain.value = 0; osc.connect(gain).connect(audio.destination); osc.start(); } catch { audio = null; } }
function hear() { if (!audio) return; const on = runner && !port && board.tone && !mute && board.tone.f > 20; if (on) osc.frequency.setTargetAtTime(board.tone.f, audio.currentTime, .002); gain.gain.setTargetAtTime(on ? .06 : 0, audio.currentTime, .004); }

// ---------------------------------------------------------------- running a sketch
board.onSerial = (s) => { if (!port) receive(s); };
function receive(s) {
  text += s.replaceAll("\r", ""); if (text.length > 20000) text = text.slice(-15000); dirty = true;
  if (mission.game) for (const _ of s.matchAll(/JUMP/g)) game.jump();
}
function newCheck() {
  const m = {};
  check = { b: board, m, lamp: { r: 0, g: 0, b: 0 }, led: 0, get text() { return text; }, get before() { return before; }, get resets() { return resets; }, game,
    hold(name, on, ms = 300) { if (!on) { m[name] = null; return false; } m[name] ??= board.now; return board.now - m[name] >= ms * 1000; }, // true for `ms` without a break
    both(a, b, ms = 150) { if (this.hold("a", a, ms)) m.A = true; if (this.hold("b", b, ms)) m.B = true; return !!(m.A && m.B); } };
}
function start(fresh) {
  $("error").textContent = ""; badLine = 0; board.reset(); if (fresh) { text = ""; before = ""; resets = 0; newCheck(); }
  try { runner = new Runner($("code").value, board); } catch (e) { fail(e); }
  buttons(); dirty = true;
}
function reset() { if (port || !runner) return; before = text; text = ""; resets++; start(false); }
let badLine = 0;
function fail(e) {
  runner = null; board.tone = null;
  if (!(e instanceof SketchError)) { console.error(e); e = new SketchError("expression", 0, String(e.message)); }
  const say = (k, x) => L(ERR[k]).replace("{x}", x === "\u3000" ? { en: "(a wide space)", ja: "空白" }[lang] : x); let s;
  const root = String(e.arg).split(".")[0];
  if (e.code === "unknown" && REAL_ONLY.includes(root) && !(root in OBJECTS)) s = say("unsupported", root);
  else { s = say(e.code, e.arg); const m = e.code === "unknown" && nearest(String(e.arg)); if (m && m !== e.arg) s += " " + say("maybe", m); }
  badLine = e.line; $("error").textContent = (e.line ? say("line", e.line) : "") + s; paint(); buttons();
}
function buttons() { $("stop").disabled = !runner; $("run").disabled = !!port; }
function frame(t) {
  const dt = Math.min(50, t - last || 16); last = t;
  advance(dt); draw(); hear(); if (mission.game) game.draw(dt); requestAnimationFrame(frame);
}
function advance(dt) { // milliseconds
  board.temp += ((fingerDown ? 34 : 25) - board.temp) * (1 - Math.exp(-dt / 1400));
  if (!runner) { check.lamp && Object.assign(check.lamp, { r: 0, g: 0, b: 0 }); check.led = 0; return; }
  try { runner.run(dt * 1000); } catch (e) { fail(e); return; }
  check.lamp = { r: board.average(PIN.LEDR).low, g: board.average(PIN.LEDG).low, b: board.average(PIN.LEDB).low }; check.led = board.average(PIN.PWM0).high;
  if (mission.game) game.step(dt);
  if (!done.has(mission.id) && mission.check(check)) complete();
}
let beat = 0;
function draw() {
  for (const c of "rgb") lamps[c].setAttribute("opacity", Math.sqrt(check.lamp ? check.lamp[c] : 0)); led.setAttribute("opacity", Math.sqrt(check.led || 0));
  pointer.setAttribute("transform", `translate(${BENCH_AT.knob}) rotate(${(board.knob / 1023) * 270 - 135})`); hand.setAttribute("opacity", fingerDown ? .75 : 0);
  beat += .04; waves.forEach((w, i) => { const u = (beat + i / 3) % 1; w.setAttribute("r", 8 + u * 9); w.setAttribute("opacity", runner && board.tone ? 1 - u : 0); });
  if (!dirty) return; dirty = false;
  if (plotting) plot(); else { const e = $("text"), end = e.scrollTop + e.clientHeight > e.scrollHeight - 40; e.textContent = text; if (end) e.scrollTop = e.scrollHeight; }
}
function plot() { // every number at the start of a line, or after a colon, as one curve
  const c = $("plot"), g = c.getContext("2d"), rows = text.split("\n").slice(0, -1).map((l) => (l.match(/-?\d+(\.\d+)?/) || [])[0]).filter((x) => x !== undefined).map(Number).slice(-150);
  g.clearRect(0, 0, c.width, c.height); if (rows.length < 2) return;
  let a = Math.min(...rows), b = Math.max(...rows); if (a === b) { a -= 1; b += 1; }
  g.font = "18px Menlo, monospace"; g.fillStyle = "#9fc6c0"; g.fillText(b, 8, 22); g.fillText(a, 8, c.height - 8);
  g.strokeStyle = "#ffd34d"; g.lineWidth = 3; g.beginPath(); rows.forEach((v, i) => { const x = 70 + (i / 149) * (c.width - 80), y = 14 + (1 - (v - a) / (b - a)) * (c.height - 28); i ? g.lineTo(x, y) : g.moveTo(x, y); }); g.stroke();
}

// ---------------------------------------------------------------- the game: a board that jumps over blocks
const game = {
  x: 90, y: 0, v: 0, blocks: [], score: 0, best: store.get("best", 0), next: 1200, hit: 0, live: false,
  restart() { Object.assign(this, { y: 0, v: 0, blocks: [], score: 0, next: 1200, hit: 0 }); },
  near() { return this.y === 0 && this.blocks.some((b) => b.x > this.x && b.x - this.x < 95); }, jump() { if (this.y === 0) this.v = .62; },
  step(dt) {
    this.hit = Math.max(0, this.hit - dt); this.v -= .0018 * dt; this.y = Math.max(0, this.y + this.v * dt); if (this.y === 0) this.v = 0;
    this.next -= dt; if (this.next <= 0) { this.blocks.push({ x: 740 }); this.next = 1500 + Math.random() * 1300; }
    for (const b of this.blocks) { b.x -= .28 * dt; if (!b.over && Math.abs(b.x - this.x) < 26 && this.y < 32) { this.score = 0; this.hit = 1200; b.over = true; b.bad = true; } if (!b.over && b.x < this.x - 30) { b.over = true; this.score++; if (this.score > this.best && !query.has("selftest")) { this.best = this.score; store.set("best", this.best); } } }
    this.blocks = this.blocks.filter((b) => b.x > -40);
  },
  draw() {
    const c = $("game"), g = c.getContext("2d"), floor = 165; g.fillStyle = "#e2f3f2"; g.fillRect(0, 0, 720, 200); g.fillStyle = "#00797f"; g.fillRect(0, floor, 720, 4);
    for (const b of this.blocks) { g.fillStyle = b.bad ? "#d62828" : "#e08a00"; g.fillRect(b.x - 12, floor - 32, 24, 32); }
    g.save(); g.translate(this.x, floor - 24 - this.y); if (this.hit) g.rotate(.35); g.fillStyle = "#1d1d1f"; g.beginPath(); g.roundRect(-17, -24, 34, 48, 4); g.fill(); g.fillStyle = "#b9c4c4"; g.fillRect(-11, -29, 9, 9); g.fillRect(2, -29, 9, 9); g.fillStyle = this.y > 0 ? "#35eb50" : "#ffd34d"; g.beginPath(); g.arc(-5, 14, 4, 0, 7); g.fill(); g.fillStyle = "#fff"; g.fillRect(-9, -9, 4, 6); g.fillRect(5, -9, 4, 6); g.restore();
    g.fillStyle = "#0d3438"; g.font = "bold 22px system-ui, sans-serif"; g.fillText(runner || port ? (this.hit ? L(T.ouch) : `${this.score} ${L(T.score)}   ★ ${this.best}`) : L(T.gameWait), 16, 32);
  },
};
if (!CanvasRenderingContext2D.prototype.roundRect) CanvasRenderingContext2D.prototype.roundRect = function (x, y, w, h) { this.rect(x, y, w, h); };

// ---------------------------------------------------------------- a mission is done
function complete() {
  done.add(mission.id); store.set("done", [...done]); page(); if (query.has("selftest")) return;
  const b = document.createElement("b"), all = done.size === MISSIONS.length; b.textContent = (all ? "🎉 " : mission.icon + " ") + L(all ? T.all : T.done); $("cheer").replaceChildren(b);
  for (let i = 0; i < 60; i++) { const e = document.createElement("i"); e.style.left = Math.random() * 100 + "%"; e.style.background = ["#ffd34d", "#00a08a", "#e5383b", "#4aa3ff", "#8e44ad"][i % 5]; e.style.animationDelay = Math.random() * .7 + "s"; $("cheer").append(e); }
  setTimeout(() => $("cheer").replaceChildren(), all ? 6000 : 3200);
}

// ---------------------------------------------------------------- the editor
const escape = (s) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;");
const color = (s) => escape(s).replace(/(\/\/.*$)|("(?:[^"\\\n]|\\.)*")|\b(void|int|long|float|double|bool|byte|char|const|volatile|unsigned|String|u?int\d+_t|if|else|for|while|return|break|HIGH|LOW|INPUT|OUTPUT|INPUT_PULLUP|LED_BUILTIN|LEDR|LEDG|LEDB|SW2|SW3|A\d|D\d+|PWM\d|FALLING|true|false)\b|\b([a-zA-Z_]\w*)(?=\s*\()|\b(\d[\w.]*)\b|(^\s*#.*$)/gm, (m, c, q, k, f, n, h) => `<span class="${c || h ? "c" : q ? "s" : k ? "k" : f ? "f" : "p"}">${m}</span>`);
function paint() { const v = $("code").value; $("paint").innerHTML = color(v) + "\n"; $("lines").innerHTML = v.split("\n").map((_, i) => (i + 1 === badLine ? `<b>${i + 1}</b>` : i + 1)).join("\n"); scroll(); }
function scroll() { const e = $("code"); $("paint").style.transform = `translate(${-e.scrollLeft}px,${-e.scrollTop}px)`; $("lines").style.transform = `translateY(${-e.scrollTop}px)`; }
$("code").oninput = () => { badLine = 0; store.set("code-" + mission.id, $("code").value); paint(); }; $("code").onscroll = scroll;
$("code").onkeydown = (e) => { if (e.key === "Enter" && (e.ctrlKey || e.metaKey)) { e.preventDefault(); $("run").click(); } };
const flash = (b, s) => { const old = b.textContent; b.textContent = s; setTimeout(() => { if (b.textContent === s) b.textContent = old; }, 1500); };
const copy = async (b, s) => { try { await navigator.clipboard.writeText(s); } catch { const a = document.createElement("textarea"); a.value = s; document.body.append(a); a.select(); document.execCommand("copy"); a.remove(); } flash(b, L(T.copied)); };
$("run").onclick = () => { if (innerWidth <= 900) $("benchBox").scrollIntoView({ behavior: "smooth" }); audioOn(); audio?.resume(); if (mission.game) game.restart(); start(true); }; $("stop").onclick = () => { runner = null; board.tone = null; board.reset(); buttons(); };
$("restore").onclick = () => { $("code").value = mission.sketch; store.set("code-" + mission.id, undefined); badLine = 0; $("error").textContent = ""; paint(); }; $("copy").onclick = () => copy($("copy"), forBoard($("code").value, myBoard));
$("sound").onclick = () => { mute = !mute; store.set("mute", mute); if (!mute) audioOn(); page(); }; $("lang").onclick = () => { lang = lang === "ja" ? "en" : "ja"; store.set("lang", lang); page(); }; $("aiCopy").onclick = () => copy($("aiCopy"), $("aiPrompt").textContent);
$("tabText").onclick = $("tabPlot").onclick = (e) => { plotting = e.currentTarget.id === "tabPlot"; $("text").hidden = plotting; $("text").style.display = plotting ? "none" : ""; $("plot").hidden = !plotting; dirty = true; page(); };
$("send").onsubmit = async (e) => { e.preventDefault(); const s = $("input").value + "\n"; $("input").value = ""; if (port) { const w = port.writable.getWriter(); try { await w.write(new TextEncoder().encode(s)); } finally { w.releaseLock(); } } else board.type(s); };

// ---------------------------------------------------------------- a real board, through Web Serial
$("connect").onclick = async () => {
  if (port) { const r = reader; reader = null; try { await r?.cancel(); } catch { /* already gone */ } return; }
  if (!navigator.serial) { $("error").textContent = L(T.noSerial); return; }
  let p; try { p = await navigator.serial.requestPort({ filters: [{ usbVendorId: 0x1fc9 }] }); } catch { return; } // nothing chosen
  try { await p.open({ baudRate: 115200 }); } catch { $("error").textContent = L(T.serialFail); return; }
  runner = null; board.tone = null; board.reset(); port = p; text = L(T.connected) + "\n"; $("error").textContent = ""; game.restart(); buttons(); page(); dirty = true;
  const clock = setInterval(() => { if (mission.game) { game.step(16); if (!done.has("game") && game.score >= 5) complete(); } }, 16), decoder = new TextDecoder();
  try { reader = p.readable.getReader(); const mine = reader; for (;;) { const { value, done: end } = await mine.read(); if (end) break; receive(decoder.decode(value, { stream: true })); } mine.releaseLock(); } catch { /* unplugged */ }
  clearInterval(clock); try { await p.close(); } catch { /* unplugged */ }
  port = reader = null; receive("\n" + L(T.gone) + "\n"); buttons(); page();
};

// ---------------------------------------------------------------- the words on the page
function choose(m) {
  mission = m; runner = null; board.tone = null; board.reset(); text = before = ""; newCheck(); game.restart(); badLine = 0; $("error").textContent = ""; $("code").value = store.get("code-" + m.id, null) ?? m.sketch; $("code").scrollTop = 0;
  svg.setAttribute("viewBox", m.view.join(" ")); svg.dataset.parts = (m.view[0] < -60 ? "left " : "") + (m.view[0] + m.view[2] > 100 ? "right" : ""); $("game").hidden = !m.game; $("hintBox").open = false; dirty = true; store.set("last", m.id); buttons(); paint(); page();
}
// A link that opens X with a text ready to edit. The page itself sends nothing: the visitor decides there whether to post
// How often the page is opened, counted by GoatCounter: the address of a picture of one dot says the language and the site the visitor
// came from. No script, no cookie. Only the published page counts: not a copy, a local file or the video. "" counts nothing.
// Its server drops a connection now and then: try again, which counts no one twice (the same visitor counts once in 8 hours)
const COUNTER = "mcx-playground", COUNTING = COUNTER && location.hostname === "teddokano.github.io" && parent === window && !navigator.webdriver && !query.has("selftest");
function count(tries = 5) {
  if (!COUNTING || !tries) return;
  const dot = new Image(), l = lang === "ja" ? "ja" : "en"; dot.referrerPolicy = "no-referrer"; dot.onerror = () => setTimeout(count, 3000, tries - 1);
  dot.src = `https://${COUNTER}.goatcounter.com/count?${new URLSearchParams({ p: `/play/${l}`, t: `MCX Playground (${l})`, r: document.referrer, rnd: Math.random().toString(36).slice(2, 8) })}`;
}
const postLink = (text) => `<a class="post" target="_blank" rel="noopener noreferrer" href="https://x.com/intent/tweet?${new URLSearchParams({ text, url: `https://teddokano.github.io/mcx-arduino-core/play/?lang=${lang}`, hashtags: "MCXPlayground,McxArduinoCore" }).toString().replaceAll("+", "%20").replaceAll("&", "&amp;")}">${L(T.post)}</a>`;
function page() {
  document.documentElement.lang = lang; document.title = "MCX Playground - " + L(T.sub);
  for (const k of ["sub", "run", "stop", "restore", "copy", "realTitle", "realLabel", "aiTitle", "aiText", "aiCopy", "nextTitle", "foot"]) $(k).textContent = L(T[k]);
  $("realText").innerHTML = L(T.realText); $("counted").innerHTML = COUNTING ? L(T.counted) : ""; $("how").innerHTML = L(T.how); $("who").innerHTML = L(T.who); $("first").innerHTML = L(T.first); $("nextText").innerHTML = L(T.nextText); $("lang").textContent = L(T.other); $("sound").textContent = mute ? "🔇" : "🔊"; $("sound").setAttribute("aria-pressed", !mute); $("sound").setAttribute("aria-label", L(T.sound));
  $("proud").hidden = done.size < MISSIONS.length; $("proud").innerHTML = `${L(T.proud)} ${postLink(L(T.proudPost))}`; $("like").innerHTML = `${L(T.like)} ${postLink(L(T.likePost))}`;
  $("stamps").textContent = `${L(T.stamps)} ${done.size} / ${MISSIONS.length}`; $("title").textContent = `${mission.icon} ${MISSIONS.indexOf(mission) + 1}. ${L(mission.title)}`;
  const [file, en, ja] = mission.doc.split(":"), path = { tutorial: "TUTORIAL", more: "docs/more_sketches" }[file];
  $("story").innerHTML = L(mission.story) + ` <a href="${REPO}${path}${lang === "ja" ? ".ja" : ""}.md#${encodeURIComponent(lang === "ja" ? ja : en)}">${L(T.more)}</a>`;
  $("todo").innerHTML = (done.has(mission.id) ? "✅ " : "🎯 ") + L(mission.todo); $("todo").classList.toggle("done", done.has(mission.id)); $("hintLabel").textContent = L(T.hint); $("hint").innerHTML = L(mission.hint);
  $("missions").replaceChildren(...MISSIONS.map((m, i) => { const b = document.createElement("button"); b.innerHTML = `<i>${m.icon}</i>${i + 1}. ${L(m.title)}`; b.classList.toggle("done", done.has(m.id)); b.setAttribute("aria-current", m === mission); b.onclick = () => choose(m); return b; }));
  $("knobLabel").textContent = L(T.knob); $("finger").textContent = L(T.finger); $("knobBox").style.display = mission.view[0] < -60 ? "" : "none"; $("finger").style.display = mission.needs ? "" : "none";
  $("tabText").textContent = L(T.text); $("tabPlot").textContent = L(T.plot); $("tabText").setAttribute("aria-pressed", !plotting); $("tabPlot").setAttribute("aria-pressed", plotting); $("connect").textContent = L(port ? T.disconnect : T.connect); $("sendButton").textContent = L(T.send);
  $("input").placeholder = L(T.type); $("input").setAttribute("aria-label", L(T.type)); $("code").setAttribute("aria-label", L(T.codeLabel)); svg.setAttribute("aria-label", L(T.bench));
  $("board").replaceChildren(...Object.entries(REAL).map(([k, b]) => new Option(b.name, k, false, k === myBoard))); $("realNote").textContent = REAL[myBoard].lacks ? L(T.lacks) : ""; $("aiPrompt").textContent = L(T.aiPrompt).replace("{board}", REAL[myBoard].name);
}
$("board").onchange = (e) => { myBoard = e.target.value; store.set("board", myBoard); page(); };

// ?selftest: every mission as it starts must not pass, and must pass with its answer. The result is in window.RESULT
function selftest() {
  const out = [], keep = done, saved = MISSIONS.map((m) => [m, store.get("code-" + m.id, null)]);
  for (const m of MISSIONS) for (const answered of [false, true]) {
    if (!answered && m.answer(m.sketch) === m.sketch) continue; // nothing to change in it: played, not written
    done = new Set(); board.eeprom.fill(255); choose(m); setKnob(512); $("code").value = answered ? m.answer(m.sketch) : m.sketch; start(true); let err = $("error").textContent;
    const moves = [...(m.play || [])]; let ms = 0, warm = null;
    while (ms < 15000 && !done.has(m.id) && !err) {
      while (moves.length && moves[0][0] <= ms) { const [, what, v] = moves.shift(); if (what === "knob") setKnob(v); else if (what === "temp") warm = v; else if (what === "reset") reset(); else board.press(what, v); }
      if (warm !== null) board.temp = warm; if (answered) m.auto?.(check); advance(16); ms += 16; err = $("error").textContent;
    }
    board.press("sw2", false); board.press("sw3", false); board.temp = 25;
    out.push({ id: m.id, answered, ok: done.has(m.id) === answered && !err, ms, err });
  }
  done = keep; store.set("done", [...done]); saved.forEach(([m, s]) => store.set("code-" + m.id, s ?? undefined)); board.eeprom.fill(255); choose(MISSIONS[0]); return out;
}
newCheck(); choose(MISSIONS.find((m) => m.id === (query.get("mission") || store.get("last", ""))) || MISSIONS[0]);
if (query.has("selftest")) { window.RESULT = selftest(); $("text").textContent = window.RESULT.map((r) => `${r.ok ? "OK" : "NG"} ${r.id} ${r.answered ? "with the answer" : "as it starts"} ${r.ms} ms ${r.err}`).join("\n"); }
else { count(); requestAnimationFrame(frame); }
