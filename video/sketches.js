// The video of docs/more_sketches.md: what each sketch does, one after another. The short moving pictures in the documents are cut from it.
const DEMOS = 9;
let demoNo = 0;
const headNo = el(topBar, "", { left: 40, top: 0, lineHeight: "90px", fontSize: 34, fontWeight: 800, color: "#00797f", whiteSpace: "nowrap" }), headParts = el(topBar, "", { right: 40, top: 0, lineHeight: "90px", fontSize: 27, fontWeight: 600, color: "#4d6667", whiteSpace: "nowrap" });
setHTML(headNo, -1, ""); setHTML(headParts, -1, "");
headParts.style.left = "auto";
function demo(title, parts, name, body) { // one sketch: body(scene, start) draws it and says its captions
  const s = scene(), t = T, n = ++demoNo; chapters.push([t, L(title)]);
  setHTML(headNo, t, `${n} / ${DEMOS}　${L(title)}`); setHTML(headParts, t, L({ ja: "部品: ", en: "Parts: " }) + L(parts)); sfx(t + 0.1, "step");
  enter(s, t, 0.3); const loop = body(s, t); if (loop) loops.push([name, ...loop]); leave(s, T - 0.05, 0.25);
}
const CODE = [40, 30, 850, 750], TOP = [920, 30, 960, 480], LOW = [920, 530, 960, 250], ALL = [920, 30, 960, 750];
const none = { ja: "なし（ボードだけ）", en: "none, only the board" };
const card = (s, box, css = {}) => el(s, "card abs", { left: box[0], top: box[1], width: box[2], height: box[3], overflow: "hidden", ...css });
// What to change on the other boards, at the foot of the sketch: [[board, from, to], ...]. No words, so that it reads in both languages
const others = (c, list) => list.map(([name, a, b], i) => el(c, "", { left: 40, top: 750 - 61 * (list.length - i) - 12, width: 770, height: 54, lineHeight: "50px", borderRadius: "14px", background: "#fff3d6", border: "2px solid #e8a200", fontSize: 29, fontWeight: 700, textAlign: "center", whiteSpace: "nowrap" }, `FRDM-MCX${name}: <span style="position:static;font-family:Menlo,monospace">${a} <span style="position:static;color:#c46a00">→ ${b}</span></span>`));
// A small board with a ring around one place (mm)
const TEMP = { A153: BENCH_AT.temp, A156: [43.7, 71.3], N947: [23.3, 97.6] }; // U5 and U6 in the schematics, from the photos in img/
function small(c, name, x, y, k, at, r, t, t1 = 1e4) { const b = board(c, name, x, y, k), p = b.at(...at); ring(b.g, p.x, p.y, r, t, t1); return b; }
const HALF = [-14, 46.5, 88, 44]; // the lower half of the board
const press = (t0, list, d = 0.45) => list.map((a) => { sfx(t0 + a, "click"); return [t0 + a, t0 + a + d]; });

// ================================================================ opening
{
  const s = scene(); anim(s, { o: 1 }, 0, 0.01); anim(topBar, { o: 1, y: 0 }, 7.2, 0.4, "out");
  card(s, [980, 60, 860, 690]); bench(s, [990, 70, 840, 670], [-73, -6, 191, 102], { knob: track([[0, .1], [2.5, .9], [5, .2], [8, .7]]), led: track([[0, .05], [2.5, .9], [5, .1], [8, .7]]), green: (t) => (t % 1 < .5 ? 1 : 0), buzzer: during([3, 3.4], [4, 4.4]) });
  const a = el(s, "h1", { left: 110, top: 190, fontSize: JA ? 92 : 86, lineHeight: "1.3", whiteSpace: "nowrap" }, L({ ja: "見てわかる<br>Arduinoの作例集", en: "Nine sketches<br>to try next" })), b = el(s, "", { left: 116, top: 480, fontSize: 42, fontWeight: 700, color: "#00797f", whiteSpace: "nowrap" }, L({ ja: "FRDMボードでできる、9つのこと", en: "What an FRDM board can do" }));
  base(a, { x: -40, o: 0 }); anim(a, { x: 0, o: 1 }, 0.2, 0.6, "out"); base(b, { x: -40, o: 0 }); anim(b, { x: 0, o: 1 }, 0.5, 0.6, "out");
  cap({ ja: "LEDが光ったら、次は何をしましょう？<br>短いスケッチを<b>9つ</b>、続けて見ていきます。", en: "The LED blinks. What next?<br>Here are <b>nine</b> short sketches, one after another." }, null, 5);
  cap({ ja: "はじめの4つは、<b>ボードだけ</b>でできます。", en: "The first four need <b>only the board</b>." }, null, 2.6);
  leave(s);
}
// ================================================================ 1
demo({ ja: "ボタンで光らせる", en: "Light it with a button" }, none, "button", (s, t) => {
  const p = during(...press(t, [3, 4.5, 6, 16.6, 18.1, 19.6], 0.8));
  sketch(s, CODE, ["void setup() {", "  pinMode(LED_BUILTIN, OUTPUT);", "  pinMode(SW2, INPUT_PULLUP);", "}", "", "void loop() {", "  digitalWrite(LED_BUILTIN,", "               digitalRead(SW2));", "}"], 29, [[t + 2.4, [7, 8]]]);
  card(s, ALL); bench(s, [930, 36, 940, 400], HALF, { SW2: p, green: p }, BENCH, "");
  el(s, "", { left: 950, top: 520, width: 900, height: 2, background: "#d3dfdf" }); el(s, "", { left: 960, top: 605, fontSize: 38, fontWeight: 800, color: "#e8332a" }, "SW2");
  ["A153", "A156", "N947", "N236", "C444"].forEach((n, i) => { const x = 1085 + i * 160, b = small(s, n, x, 535 + (112.7 - BOARDS[n].h) * 1.75, 1.75, BOARDS[n].buttons.SW2, 17, t + 0.3); b.g.querySelector(".hl").style.borderWidth = "5px"; el(s, "ctr", { left: x - 30, top: 738, width: 153, fontSize: 25, fontWeight: 700, color: n === "A153" ? "#c46a00" : "#1769aa" }, n); });
  const v = el(s, "ctr", { left: 920, top: 445, width: 960, fontSize: 46, fontWeight: 800, fontFamily: "Menlo,monospace" }); extra.push((x) => { v.innerHTML = p(x) ? '<span style="position:static;color:#d62828">SW2 = LOW</span>' : '<span style="position:static;color:#7d9597">SW2 = HIGH</span>'; });
  cap({ ja: "<b>SW2</b>を押している間だけ、LEDが光ります。", en: "The LED is on while you hold <b>SW2</b>." }, null, 7.4);
  cap({ ja: "USBを上にして見ると、SW2は<b>A153だけ左下</b>、<br>ほかのボードでは<b>右下</b>にあります。", en: "With the USB connector at the top, SW2 is at the <b>lower left on A153</b>,<br>and at the <b>lower right</b> on the other boards." }, null, 6.8);
  cap({ ja: "ボタンは押すと<b>LOW</b>、LEDも<b>LOW</b>で点きます。<br>だから、読んだ値をそのまま渡すだけです。", en: "The button reads <b>LOW</b> when pressed, and <b>LOW</b> lights the LED.<br>So the sketch just passes on what it reads." }, null, 6);
  return [t + 2.5, t + 7];
});
// ================================================================ 2
demo({ ja: "押した瞬間をつかまえる（割り込み）", en: "Catch the press: interrupts" }, none, "interrupt", (s, t) => {
  const hits = [3.6, 6, 8.4, 12.4, 14.4], p = during(...press(t, hits, 0.35)), marks = [[t + .5, [12, 17]]];
  hits.forEach((a) => marks.push([t + a, [3, 5]], [t + a + .5, [13, 16]], [t + a + 1.1, [12, 17]]));
  sketch(s, CODE, ["volatile bool pressed = false;", "", "void callback() {", "  pressed = true;", "}", "", "void setup() {", "  // ...", "  attachInterrupt(", "    digitalPinToInterrupt(SW2), callback, FALLING);", "}", "void loop() {", "  if (pressed) {", "    pressed = false;", "    // turn the LED on or off", "  }", "}"], 24, marks);
  card(s, TOP); bench(s, [930, 40, 940, 460], HALF, { SW2: p, blue: (x) => hits.filter((a) => x >= t + a + .1).length % 2 }, BENCH, "");
  monitor(s, LOW, hits.map((a) => [t + a + .3, "SW2 pressed"]), 4);
  cap({ ja: "押すたびに、青のLEDが<b>点いたり消えたり</b>します。", en: "Each press turns the blue LED <b>on or off</b>." }, null, 8.4);
  cap({ ja: "<code>loop()</code>が何をしていても、押された瞬間に<br><b>callback()が割り込んで</b>動きます。", en: "Whatever loop() is doing, <b>callback() cuts in</b><br>the moment the button is pressed." }, null, 6.6);
  return [t + 3.2, t + 8.2];
});
// ================================================================ 3
demo({ ja: "温度を測る（I²C）", en: "Read the temperature (I²C)" }, none, "temperature", (s, t) => {
  const f = track([[t + 4, 0], [t + 4.8, 1], [t + 9.2, 1], [t + 9.8, 0]]), temp = track([[t + 4.8, 24.4], [t + 9.2, 30.9], [t + 16, 25.4]]), lines = []; for (let a = 1; a < 20; a += 1) lines.push([t + a, (Math.round(temp(t + a) * 8) / 8).toFixed(4)]);
  sketch(s, CODE, ["#include <Wire.h>", "", "void loop() {", "  Wire1.beginTransmission(0x48);", "  Wire1.write(0x00);", "  Wire1.endTransmission(false);", "", "  Wire1.requestFrom(0x48, 2);", "  byte high = Wire1.read();", "  byte low = Wire1.read();", "", "  int16_t raw = (high << 8) | low;", "  Serial.println(raw / 256.0, 4);", "  delay(1000);", "}"], 27, [[t + 10.4, [4, 6]], [t + 12.6, [8, 10]]]);
  card(s, TOP); bench(s, [930, 40, 940, 460], [-14, 50, 80, 40], { finger: f }, BENCH, ""); monitor(s, [920, 530, 420, 250], lines, 4);
  const c = card(s, [1360, 530, 520, 250]); el(c, "", { left: 22, top: 10, fontSize: 24, fontWeight: 700, color: "#4d6667" }, L({ ja: "温度", en: "Temperature" })); c.insertAdjacentHTML("beforeend", '<svg style="left:0;top:0" width="520" height="250"><path fill="none" stroke="#e5383b" stroke-width="7" stroke-linejoin="round" stroke-linecap="round"/></svg>'); const g = c.querySelector("path");
  extra.push((x) => { let d = ""; for (let a = 0; a <= Math.min(16, x - t); a += .2) d += (d ? "L" : "M") + (20 + a * 29) + " " + (225 - (temp(t + a) - 24) * 23); g.setAttribute("d", d || "M0 0"); });
  cap({ ja: "ボードに載っている<b>温度センサー</b>を読みます。", en: "This reads the <b>temperature sensor</b> on the board." }, null, 4);
  cap({ ja: "センサーに<b>指を当てる</b>と、数字が上がっていきます。", en: "Put a <b>finger</b> on it, and the numbers go up." }, null, 6);
  cap({ ja: "I²Cでは、相手を<b>番地（0x48）</b>で呼び、<br>ほしいデータを読み取ります。", en: "On I²C, you call a device by its <b>address (0x48)</b>,<br>and read the data you want." }, null, 5.4);
  const w = card(s, ALL), w0 = T; base(w, { o: 0 }); show(w, w0, .25); el(w, "ctr", { left: 0, top: 16, width: 960, fontSize: 32, fontWeight: 800, color: "#e8332a" }, L({ ja: "温度センサー（P3T1755）の場所", en: "Where the sensor is (P3T1755)" }));
  [["A153", "Wire1"], ["A156", "Wire"], ["N947", "Wire1"]].forEach(([n, bus], i) => { const k = 5, x = 32 + i * 314, y = 76 + (112.1 - BOARDS[n].h) * k, b = small(w, n, x, y, k, TEMP[n], 34, w0 + .4 + i * .5), p = b.at(...TEMP[n]); sfx(w0 + .4 + i * .5, "pop");
    b.g.insertBefore(el(b.g, "", { left: p.x - 8, top: p.y - 10, width: 16, height: 20, background: "#55555c", border: "1px solid #ddd", borderRadius: "2px" }), b.g.querySelector(".hl"));
    el(w, "ctr", { left: x - 20, top: 650, width: 53.34 * k + 40, fontSize: 32, fontWeight: 800, lineHeight: "1.35" }, `${n}<br><span style="position:static;font-family:Menlo,monospace;font-size:28px;color:${bus === "Wire" ? "#c46a00" : "#4d6667"}">${bus}</span>`); });
  cap({ ja: "温度センサーは、<b>A153・A156・N947</b>のボードに載っています。<br>A156では、Wire1をWireに変えます。", en: "The sensor is on the <b>A153, A156 and N947</b> boards.<br>On A156, use Wire in place of Wire1." }, null, 8.5);
  return [t + 3.6, t + 9.8];
});
// ================================================================ 4
demo({ ja: "電源を切っても忘れない（EEPROM）", en: "Remember with the power off: EEPROM" }, none, "eeprom", (s, t) => {
  const hits = [3.4, 5.4, 7.4], p = during(...press(t, hits, .4)), out = t + 10.6, back = t + 13, lines = [[t + .6, "started 1 times"], ...hits.map((a, i) => [t + a + .5, `started ${i + 2} times`]), [back + .6, "started 5 times"]];
  sketch(s, CODE, ["#include <EEPROM.h>", "", "void setup() {", "  Serial.begin(115200);", "", "  uint32_t starts;", "  EEPROM.get(0, starts);", "  if (starts == 0xFFFFFFFF)", "    starts = 0;", "  starts++;", "  EEPROM.put(0, starts);", "", "  Serial.print(\"started \");", "  Serial.print(starts);", "  Serial.println(\" times\");", "}"], 27, [[t + 2.8, 7], [t + 5.4, 10], [t + 7.4, 11]]);
  const c = card(s, TOP), b = board(c, "A153", 330, 60, 5.6), pl = plug(b); base(pl, { y: 0 }); anim(pl, { y: -70 }, out, .3); anim(pl, { y: 0 }, back - .3, .3, "out"); sfx(out, "plug"); sfx(back, "plug");
  const sw = b.at(...b.b.buttons.SW1); ring(b.g, sw.x, sw.y, 40, t + 1.2, t + 9.6); const f = el(b.g, "", { left: sw.x - 26, top: sw.y - 26, width: 52, height: 52, borderRadius: "50%", background: "#ff8a00" }); extra.push((x) => (f.style.opacity = .85 * p(x))); el(c, "", { left: 720, top: 92, fontSize: 36, fontWeight: 800, color: "#e8332a" }, "RESET");
  const pw = glow(b, b.small[0], 26, ...GREEN); extra.push((x) => (pw.style.opacity = x > out && x < back ? 0 : 1));
  const off = el(c, "", { left: 0, top: 0, width: 960, height: 480, background: "rgba(13,52,56,.45)" }); base(off, { o: 0 }); show(off, out + .1, .2); hide(off, back, .2);
  monitor(s, LOW, lines, 4);
  cap({ ja: "ふつうの変数は、<b>RESET</b>を押すと消えます。<br>EEPROMに書いた数は、残ります。", en: "Ordinary variables are lost at <b>RESET</b>.<br>What is written to the EEPROM stays." }, null, 9);
  cap({ ja: "<b>ケーブルを抜いても</b>、続きから数えます。<br>設定やハイスコアの保存に使えます。", en: "Even <b>unplugged</b>, it goes on from where it was.<br>Use it for settings and high scores." }, null, 6.6);
  return [t + 3, t + 9];
});
// ================================================================ the ones with parts
door({ ja: "部品をつないでみよう", en: "Now with a few parts" }, { ja: "ピンは3.3V。5Vの信号はつながないでください", en: "The pins are 3.3 V: never connect a 5 V signal" });
// ================================================================ 5
demo({ ja: "つまみを読む（analogRead）", en: "Read a knob: analogRead" }, { ja: "10kΩの可変抵抗", en: "a 10kΩ potentiometer" }, "analog_read", (s, t) => {
  const k = track([[t + 2, .1], [t + 4, .95], [t + 5.4, .55], [t + 7, .1], [t + 9.4, .1], [t + 11.4, 1], [t + 13.4, 0], [t + 15, .5], [t + 18, .5], [t + 20.5, 0], [t + 23, 1], [t + 25, .6]]), lines = []; for (let a = .4; a < 27; a += .2) lines.push([t + a, "A0 = " + Math.round(k(t + a) * 1023)]);
  const c = sketch(s, CODE, ["void setup() {", "  Serial.begin(115200);", "}", "", "void loop() {", "  int value = analogRead(A0);", "", "  Serial.print(\"A0 = \");", "  Serial.println(value);", "  delay(200);", "}"], 29, [[t + 2, 6]]); others(c, [["N947", "A0", "A2"]]);
  card(s, TOP); bench(s, [930, 40, 940, 460], [-74, 22, 122, 54], { knob: k }, BENCH, "knob"); monitor(s, LOW, lines, 4);
  cap({ ja: "つまみを回すと、<b>0から1023</b>の数字になって届きます。", en: "Turn the knob, and you get a number from <b>0 to 1023</b>." }, null, 7.4);
  cap({ ja: "<b>FRDM-MCXN947</b>のA0とA1は、アナログ値を読めません。<br>つまみをA2につなぎ、スケッチの<b>A0もA2に</b>変えてください。", en: "On <b>FRDM-MCXN947</b>, A0 and A1 cannot read a voltage.<br>Wire the knob to A2, and <b>change A0 to A2</b> in the sketch." }, null, 7.4);
  cap({ ja: "0が<b>0V</b>、1023が<b>3.3V</b>。電圧を、数字で読んでいます。<br>明るさや音のセンサーも、読み方は同じです。", en: "0 is <b>0 V</b> and 1023 is <b>3.3 V</b>: it measures a voltage.<br>Many light and sound sensors are read the same way." }, null, 7);
  return [t + 2, t + 7.2];
});
// ================================================================ 6
demo({ ja: "明るさを変える（analogWrite）", en: "Change the brightness: analogWrite" }, { ja: "可変抵抗、LED、1kΩの抵抗", en: "the knob, an LED, a 1kΩ resistor" }, "analog_write", (s, t) => {
  const k = track([[t + 2, .08], [t + 4.4, 1], [t + 7, .08], [t + 9.5, .25], [t + 11.5, .25], [t + 13, .75], [t + 15, .75], [t + 16, .4]]);
  const c = sketch(s, CODE, ["void setup() {", "}", "", "void loop() {", "  int value = analogRead(A0);", "", "  // 0-1023 -> 0-255", "  analogWrite(PWM0, value >> 2);", "  delay(200);", "}"], 29, [[t + 2, 5], [t + 3.4, 8]]); others(c, [["N947", "A0", "A2"], ["C444", "PWM0", "D3"]]);
  card(s, TOP); bench(s, [930, 40, 940, 460], [-74, 24, 122, 54], { knob: k, led: k }, BENCH, "left"); wave(s, LOW, k, () => 7, "#8e44ad", "PWM0");
  cap({ ja: "さっきのつまみで、LEDの<b>明るさ</b>が変わります。", en: "The same knob now changes the LED's <b>brightness</b>." }, null, 7.4);
  cap({ ja: "ピンが、とても速く<b>点いたり消えたり</b>しています。<br>点いている時間が長いほど、明るく見えます。", en: "The pin goes <b>on and off</b> very fast.<br>The longer it is on each time, the brighter it looks." }, null, 7);
  return [t + 2, t + 7.2];
});
// ================================================================ 7
demo({ ja: "音を鳴らす（tone）", en: "Play a sound: tone" }, { ja: "圧電ブザー（発振回路なし）", en: "a passive piezo buzzer" }, "tone", (s, t) => {
  const notes = [], play = (a, f, d) => { notes.push([t + a, t + a + d, f]); sounds.push([+(t + a).toFixed(3), ["square", f, d, 0.12]]); };
  [2.4, 3.4, 4.4, 5.4].forEach((a) => play(a, 440, .2)); [[262, 1], [262, 1], [392, 1], [392, 1], [440, 1], [440, 1], [392, 2]].reduce((a, [f, n]) => { play(a, f, .32 * n - .05); return a + .36 * n; }, 8.2); [[349, 1], [349, 1], [330, 1], [330, 1], [294, 1], [294, 1], [262, 2]].reduce((a, [f, n]) => { play(a, f, .32 * n - .05); return a + .36 * n; }, 11.2);
  const now = (x) => notes.find(([a, b]) => x >= a && x < b), on = (x) => (now(x) ? 1 : 0);
  sketch(s, CODE, ["#define BUZZER_PIN D13", "", "void setup() {", "}", "", "void loop() {", "  tone(BUZZER_PIN, 440, 200);", "  delay(300);", "  noTone(BUZZER_PIN);", "  delay(700);", "}"], 29, [[t + 2, 7]]);
  card(s, TOP); bench(s, [930, 40, 940, 460], [28, 17, 92, 45], { buzzer: on }, BENCH, "right"); const w = wave(s, LOW, () => .5, (x) => { const n = now(x); return n ? n[2] / 40 : 0; }, "#2e8b57", "D13");
  const hz = el(w, "", { left: 760, top: 10, fontSize: 32, fontWeight: 800, color: "#2e8b57", width: 180, textAlign: "right" }); extra.push((x) => { const n = now(x); hz.innerHTML = n ? n[2] + " Hz" : ""; });
  cap({ ja: "<b>440Hz（ラ）</b>の音を、0.2秒ずつ鳴らします。", en: "It plays <b>440 Hz (an A)</b>, 0.2 seconds at a time." }, null, 7.4);
  cap({ ja: "数字を変えれば、<b>音の高さ</b>が変わります。<br>並べれば、メロディーになります。", en: "Change the number and the <b>pitch</b> changes.<br>Put some in a row, and you have a tune." }, null, 7.4);
  return [t + 8.1, t + 11.1];
});
// ================================================================ 8
demo({ ja: "2枚のボードで話す（I²Cのターゲット）", en: "Two boards talk: an I²C target" }, { ja: "ボードをもう1枚、線を3本", en: "a second board, three wires" }, "two_boards", (s, t) => {
  const c = card(s, [40, 30, 1840, 750]), b = BOARDS.A153, dx = 105, P = BENCH_AT.pins, cols = { D19: "#d98200", D18: "#1769aa", "GND#2": "#222" };
  const wires = Object.entries(cols).map(([k, v]) => `<path d="M${P[k][0]} ${P[k][1]}H${P[k][0] + dx}" stroke="${v}" stroke-width="1.4"/>`).join("");
  const d = bench(c, [10, 0, 1820, 750], [-32, -4, 222, 92], {}, `${b.svg}<g transform="translate(${dx} 0)">${b.svg}</g>${wires}`);
  const lab = (x, y, h, sub, col) => { const e = el(c, "ctr", { left: x, top: y, width: 250, fontSize: 34, fontWeight: 800, color: col }, h + `<br><span style="position:static;font-size:26px;color:#4d6667">${sub}</span>`); e.style.lineHeight = "1.4"; };
  lab(10, 560, L({ ja: "コントローラ", en: "Controller" }), L({ ja: "話しかける側", en: "asks" }), "#d98200"); lab(1580, 560, L({ ja: "ターゲット", en: "Target" }), L({ ja: "答える側<br>番地 0x08", en: "answers,<br>at address 0x08" }), "#1769aa");
  const x0 = P.D18[0] + 3, x1 = P.D18[0] + dx - 3; // the numbers that travel along SDA
  const n = 6, step = 2.2, s0 = t + 1.6, tagAt = (from, to, a, text, col) => { const g = d.add("g", {}); g.innerHTML = `<rect x="-8" y="-4.4" width="16" height="8.8" rx="2" fill="${col}" stroke="#fff" stroke-width=".6"/><text x="0" y="2.1" font-size="6" font-weight="700" fill="#fff" text-anchor="middle" font-family="Helvetica">${text}</text>`; const f = track([[a, from], [a + .8, to]]); extra.push((x) => { g.setAttribute("opacity", x >= a && x < a + .95 ? 1 : 0); g.setAttribute("transform", `translate(${f(x)} ${P.D18[1]})`); }); sfx(a, "tick"); };
  for (let i = 0; i < n; i++) { tagAt(x0, x1, s0 + i * step, 10 + i * 7, "#d98200"); tagAt(x1, x0, s0 + i * step + 1.05, 11 + i * 7, "#1769aa"); }
  const talk = el(c, "ctr", { left: 560, top: 420, width: 720, fontSize: 36, fontWeight: 800, fontFamily: "Menlo,monospace", color: "#1d2b2c" }); extra.push((x) => { const i = Math.floor((x - s0) / step); talk.innerHTML = i < 0 || i >= n ? "" : (x - s0) % step < 1 ? `Wire.write(${10 + i * 7})` : `Wire.read() → ${11 + i * 7}`; });
  cap({ ja: "1枚が数を送ると、もう1枚が<b>1を足して</b>返します。", en: "One board sends a number, and the other <b>adds 1</b> and sends it back." }, null, 7);
  cap({ ja: "<code>Wire.begin(0x08)</code>と書くだけで、<br>ボードはI²Cの<b>答える側</b>になります。", en: "With just Wire.begin(0x08),<br>a board becomes the side that <b>answers</b>." }, null, 7);
  return [s0 - .1, s0 + step * 3 - .1];
});
// ================================================================ 9
demo({ ja: "ボードをWebサーバーに（Ethernet）", en: "The board as a web server: Ethernet" }, { ja: "W5500モジュール（N947は不要）", en: "a W5500 module (N947 needs none)" }, "ethernet", (s, t) => {
  const c = card(s, [40, 30, 850, 750]); const im = new Image(); im.src = "../img/W5500-lite_FRDM-MCXA153.png"; Object.assign(im.style, { position: "absolute", left: "30px", top: "40px", width: "790px", height: "670px", objectFit: "contain" }); c.appendChild(im);
  const w = card(s, TOP, { border: "3px solid #41606a", boxShadow: "0 10px 34px rgba(0,40,50,.35)" }); el(w, "", { left: 0, top: 0, width: 960, height: 84, background: "#41606a" }); ["#f2766b", "#f5bf4f", "#61c454"].forEach((q, i) => el(w, "", { left: 26 + i * 34, top: 31, width: 22, height: 22, borderRadius: "50%", background: q }));
  const url = el(w, "", { left: 146, top: 19, width: 780, height: 46, background: "#fff", borderRadius: "23px", lineHeight: "46px", paddingLeft: 24, fontSize: 28, color: "#334" }), text = "http://192.168.1.23", page = el(w, "", { left: 60, top: 170, fontFamily: "Menlo,monospace", fontSize: 50, lineHeight: "1.7", whiteSpace: "pre" });
  const loads = [4.4, 7.2, 10, 12.8]; loads.forEach((a) => sfx(t + a, "click")); extra.push((x) => { url.textContent = text.slice(0, Math.max(0, Math.floor((x - t - 1.6) * 9))); const i = loads.filter((a) => x >= t + a).length; page.innerHTML = i ? `A2 reads ${[0, 512, 873, 240, 655][i]}\nup for ${80 + i * 3} s` : ""; page.style.opacity = i && x - t - loads[i - 1] < .15 ? .2 : 1; });
  monitor(s, LOW, [[t + .8, "open http://192.168.1.23"]], 3);
  cap({ ja: "ボードが、自分の<b>ホームページ</b>を出します。<br>家の中のパソコンやスマートフォンで開けます。", en: "The board serves a <b>web page</b> of its own.<br>Open it on any computer or phone on your network." }, null, 7.6);
  cap({ ja: "開くたびに、<b>いまのセンサーの値</b>が見られます。<br>FRDM-MCXN947には、Ethernetが載っています。", en: "Each time you load it, you see <b>what the sensor reads now</b>.<br>FRDM-MCXN947 has Ethernet on the board." }, null, 7);
});
// ================================================================ closing
{
  chapters.push([T, L({ ja: "このあと", en: "What next" })]); anim(topBar, { o: 0 }, T, .3); const s = scene(); enter(s);
  const a = card(s, [90, 60, 850, 680]), b = card(s, [980, 60, 850, 680]);
  el(a, "ctr", { left: 0, top: 40, width: 850, fontSize: 52, fontWeight: 800, color: "#00797f" }, L({ ja: "スケッチは、全部ここに", en: "All the sketches" })); const Q = QR[LANG].length * 10; el(a, "", { left: (850 - Q) / 2, top: 135, width: Q, height: Q }); qr(a, (850 - Q) / 2, 135, 10);
  el(a, "ctr", { left: 0, top: 550, width: 850, fontSize: 32, fontWeight: 700, lineHeight: "1.5" }, L({ ja: "入門チュートリアル<br>→ 最後の表の「作例集」", en: "The tutorial, then<br>“More sketches” in its last table" }));
  el(b, "ctr", { left: 0, top: 40, width: 850, fontSize: 52, fontWeight: 800, color: "#00797f" }, "MCX Playground"); bench(b, [40, 130, 770, 380], [-73, -4, 191, 97], { knob: track([[T, .2], [T + 3, .9], [T + 6, .3], [T + 10, .9]]), led: track([[T, .1], [T + 3, .9], [T + 6, .2], [T + 10, .9]]), green: (t) => (t % 1 < .5 ? 1 : 0) });
  el(b, "ctr", { left: 0, top: 530, width: 850, fontSize: 32, fontWeight: 700, lineHeight: "1.6" }, L({ ja: "ボードがなくても、ブラウザーで試せます", en: "Try them in the browser, with no board" }) + `<br><span style="position:static;font-family:Menlo,monospace;font-size:27px;color:#00797f">${PLAY}</span>`);
  [a, b].forEach((e, i) => { base(e, { o: 0, y: 40 }); anim(e, { o: 1, y: 0 }, T + .2 + i * .4, .45, "out"); sfx(T + .25 + i * .4, "pop"); });
  cap({ ja: "スケッチと配線図は、<b>作例集のページ</b>にあります。<br>コピーして、そのまま使えます。", en: "The sketches and the wiring are in <b>More sketches</b>:<br>copy them and go." }, null, 5.4);
  cap({ ja: "気になったものから、1つどうぞ。<b>楽しんでください！</b>", en: "Pick the one you like, and <b>have fun!</b>" }, null, 4);
}
