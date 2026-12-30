// The short: FRDM-MCX boards work with the Arduino IDE. 42 seconds.
// It shows only what is in the released versions, so that it can stay on YouTube for long.
const NAMES = ["A153", "A156", "N947", "N236", "C444"];

// ================================================================ hook
part(2, DARK, (s, t) => {
  words(s, { ja: "このNXPのボード、", en: "This NXP board" }, 215, JA ? 92 : 104, 0);
  words(s, { ja: "<b>Arduino</b>で<br>動きます。", en: "runs<br><b>Arduino.</b>" }, 345, 146, t + 0.75); sfx(t + 0.75, "step");
  const k = 9, b = board(s, "A153", (1080 - 53.34 * k) / 2, 790, k), g = glow(b, b.lamp, 190, ...GREEN); lights(b, -9); base(plug(b, "#164a4e"), { y: 0 });
  base(b.g, { y: 60, s: 0.96 }); anim(b.g, { y: 0, s: 1.03 }, t, 4, "out"); blink(g, t + 1, t + 4, 0.5); // the board and its name are there in the first frame
  words(s, "FRDM-MCXA153", 1635, 52, 0, { color: "#8fd8cf" });
});
// ================================================================ the IDE: the sketch, the button, the board
part(4, LIGHT, (s, t) => {
  const up = t + 3, on = up + 1.5;
  const a = words(s, { ja: "いつもの<br><b>Arduino IDE</b>で", en: "In the<br><b>Arduino IDE</b>" }, 185, 104, t + 0.05, ink, "big dark"); hide(a, up + 0.9, 0.15);
  words(s, { ja: "ボタン1つで<br><b>書き込み</b>", en: "One button<br><b>to upload</b>" }, 185, 104, up + 1, ink, "big dark");
  const under = el(s, "abs", { left: 0, top: 1100, width: 1080, height: 820, overflow: "hidden" }); // the cable goes behind the window, and no further
  const b = board(under, "A153", 380, 90, 6), g = glow(b, b.lamp, 130, ...GREEN); base(plug(b), { y: 0 }); lights(b, -9); blink(g, on, t + 8, 0.5);
  const w = box(s, 60, 480, 960, 660, { boxShadow: "0 14px 50px rgba(0,40,40,.3)", zIndex: 3 }); base(w, { y: 60 }); anim(w, { y: 0 }, t, 0.35, "out");
  el(w, "", { left: 0, top: 0, width: 960, height: 50, background: "#f3f3f3", fontSize: 25, lineHeight: "50px", textAlign: "center", color: "#444" }, "Blink | Arduino IDE");
  el(w, "", { left: 0, top: 50, width: 960, height: 104, background: "#006d70" });
  const button = (x, d) => { const e = el(w, "", { left: x, top: 64, width: 76, height: 76, borderRadius: "50%", background: "#7fcbcd" }, `<svg width="76" height="76" fill="none" stroke="#004f54" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="${d}"/></svg>`); return e; };
  button(24, "M23 39l10 10 21-23"); const go = button(118, "M21 38h34m-14-14l14 14-14 14");
  el(w, "", { left: 226, top: 68, width: 600, height: 68, background: "#fff", fontSize: 34, fontWeight: 700, lineHeight: "68px", paddingLeft: 26, color: "#333", whiteSpace: "nowrap" }, 'FRDM-MCXA153<svg style="position:absolute;right:22px;top:24px" width="30" height="22"><path d="M4 5l11 11 11-11" fill="none" stroke="#444" stroke-width="4"/></svg>');
  const code = ["void setup() {", "  pinMode(LED_BUILTIN, OUTPUT);", "}", "void loop() {", "  digitalWrite(LED_BUILTIN, LOW);", "  delay(250);", "  digitalWrite(LED_BUILTIN, HIGH);", "  delay(250);", "}"];
  code.forEach((l, i) => { const e = el(w, "", { left: 0, top: 168 + i * 45, width: 960, height: 45, fontFamily: MONO, fontSize: 33, lineHeight: "45px", whiteSpace: "pre", paddingLeft: 80, color: "#3a4a4b" }, tint(l).replaceAll("<span", '<span style="position:static"')); el(e, "", { position: "absolute", left: 0, top: 0, width: 54, textAlign: "right", color: "#8aa8aa", fontSize: 26 }, i + 1); });
  const out = el(w, "", { left: 0, top: 588, width: 960, height: 72, background: "#e4eded", fontFamily: MONO, fontSize: 32, lineHeight: "72px", paddingLeft: 30, color: "#1f7d3a", fontWeight: 700 });
  setHTML(out, -1, ""); setHTML(out, up + 0.1, "Uploading..."); setHTML(out, on, "Done uploading."); sfx(on, "done");
  const r = el(s, "hl", { left: 164, top: 530, width: 104, height: 104, borderRadius: "50%", borderWidth: 9, zIndex: 4 }); base(r, { o: 0, s: 1.7 }); anim(r, { o: 1, s: 1 }, up - 0.75, 0.4, "out"); hide(r, up + 0.6, 0.2);
  anim(go, { s: 0.82 }, up, 0.08); anim(go, { s: 1 }, up + 0.1, 0.2, "back"); sfx(up, "click");
});
// ================================================================ the functions everyone knows, one a bar
{
  const list = (n, title, lines, draw, last) => part(1, n % 2 ? DARK : TEAL, (s, t) => {
    words(s, { ja: "いつもの書き方で", en: "The code you know" }, 190, 58, 0, { color: "#c9f0ea" });
    words(s, title, 275, 112, 0);
    const c = box(s, 60, 455, 960, 190); lines.forEach((l, i) => el(c, "", { left: 44, top: 24 + i * 72 + (lines.length === 1 ? 36 : 0), fontFamily: MONO, fontSize: 42, lineHeight: "70px", whiteSpace: "pre", fontWeight: 700, color: "#3a4a4b" }, tint(l).replaceAll("<span", '<span style="position:static"')));
    const v = box(s, 60, 680, 960, 790); draw(v, t); sfx(t, "tick");
  });
  list(0, { ja: "つまみで明るさ", en: "Turn a knob" }, ["int v = analogRead(A0);", "analogWrite(PWM0, v / 4);"], (c, t) => { const k = track([[t, .1], [t + .9, 1], [t + 1.9, .15]]); bench(c, [10, 10, 940, 770], [-74, -4, 131, 98], { knob: k, led: k }, BENCH, "left"); });
  list(1, { ja: "音を鳴らす", en: "Play a tune" }, ["tone(D13, 523, 200);"], (c, t) => { bench(c, [10, 10, 940, 770], [-4, -4, 128, 98], { buzzer: (x) => (x >= t ? 1 : 0) }, BENCH, "right"); [523, 659, 784, 1047, 784, 1047].forEach((f, i) => sounds.push([t + .1 + i * .25, ["square", f, .2, .07]])); });
  list(2, { ja: "センサーを読む", en: "Read a sensor" }, ["Wire1.requestFrom(0x48, 2);", "byte high = Wire1.read();"], (c, t) => { const lines = [], f = track([[t + .3, 24.4], [t + 1.9, 30.9]]); for (let a = 0; a < 2; a += .25) lines.push([t + a, f(t + a).toFixed(2) + " °C"]); bench(c, [10, 10, 940, 400], [-20, 52, 94, 40], { finger: track([[t, 0], [t + .4, 1]]) }, BENCH, ""); monitor(c, [30, 430, 900, 330], lines, 3, 66); });
  list(3, { ja: "モーターを動かす", en: "Move a servo" }, ["#include &lt;Servo.h&gt;".replace("&lt;", "<").replace("&gt;", ">"), "servo.write(angle);"], (c, t) => {
    const k = track([[t, 0], [t + .7, 1], [t + 1.3, .3], [t + 1.9, .9]]);
    c.insertAdjacentHTML("beforeend", '<svg style="left:0;top:0" width="960" height="790" viewBox="75 -28 440 362"><rect x="190" y="120" width="210" height="150" rx="10" fill="#2d6cb5"/><rect x="150" y="152" width="290" height="26" rx="5" fill="#245796"/><circle cx="345" cy="120" r="36" fill="#e9e9e6" stroke="#aaa" stroke-width="3"/><g class="arm"><rect x="-17" y="-112" width="34" height="132" rx="17" fill="#fff" stroke="#888" stroke-width="3"/><circle r="9" fill="#888"/></g></svg>');
    const a = c.querySelector(".arm"); extra.push((x) => a.setAttribute("transform", `translate(345 120) rotate(${-80 + 160 * k(x)})`));
  });
}
// ================================================================ libraries
part(2, LIGHT, (s, t) => {
  words(s, { ja: "定番の<br><b>ライブラリ</b>も", en: "The <b>libraries</b><br>you use, too" }, 185, 112, 0, ink, "big dark");
  ["Servo", "EEPROM", "TimerOne", "MsTimer2", "ArduinoJson", "Adafruit SSD1306", "U8g2", "LiquidCrystal", "Ethernet", "PubSubClient"].forEach((n, i) => pop(el(s, "ctr", { left: 60 + (i % 2) * 490, top: 520 + Math.floor(i / 2) * 184, width: 470, height: 158, lineHeight: "158px", borderRadius: "26px", background: i < 4 ? "#00797f" : "#b84700", color: "#fff", fontSize: n.length > 14 ? 42 : 47, fontWeight: 800, whiteSpace: "nowrap" }, n), t + .1 + i * .125, i % 2 ? null : "tick"));
});
// ================================================================ the SDK
part(2, DARK, (s, t) => {
  words(s, { ja: "もっと速く？<br><b>NXPのSDK</b>も使える", en: "Need speed?<br>Call <b>NXP's SDK</b>" }, 185, JA ? 90 : 108, 0);
  const c = box(s, 60, 500, 960, 560); ['#include "fsl_gpio.h"', "", "void loop() {", "  GPIO_PortSet(port, mask);", "  GPIO_PortClear(port, mask);", "}"].forEach((l, i) => el(c, "", { left: 44, top: 34 + i * 82, fontFamily: MONO, fontSize: 45, lineHeight: "82px", whiteSpace: "pre", fontWeight: 700, color: "#3a4a4b" }, tint(l).replaceAll("<span", '<span style="position:static"')));
  const row = (y, name, w, color, d, v) => { el(s, "", { left: 60, top: y, fontSize: 42, fontWeight: 700, fontFamily: MONO, color: "#c9f0ea" }, name); const b = el(s, "", { left: 60, top: y + 62, height: 62, width: 0, background: color, borderRadius: "12px" }); base(b, { w: 0 }); anim(b, { w }, t + d, .7, "out"); const n = el(s, "", { left: 60 + w + 22, top: y + 62, lineHeight: "62px", fontSize: 44, fontWeight: 800, color: "#fff", whiteSpace: "nowrap" }, v); base(n, { o: 0 }); show(n, t + d + .4, .2); };
  row(1110, "digitalWrite()", 640, "#7fcbcd", .5, "785 ns"); row(1275, "SDK", 19, "#ffd34d", 1.2, "23 ns"); sfx(t + 1.2, "step");
  words(s, { ja: "ピンを1回切り替える時間（FRDM-MCXA153で実測）", en: "Time for one pin toggle, measured on FRDM-MCXA153" }, 1425, 34, 0, { fontWeight: 600, color: "#9fc6c0" });
});
// ================================================================ boards
part(2, TEAL, (s, t) => {
  words(s, { ja: "選べる<b>5枚</b>", en: "<b>Five</b> boards" }, 190, 150, 0);
  const at = [[80, 480], [400, 480], [720, 480], [240, 1010], [560, 1010]], k = 3.7;
  NAMES.forEach((n, i) => { const g = el(s, "abs", { left: at[i][0], top: at[i][1], width: 280, height: 500 }), b = board(g, n, (280 - 53.34 * k) / 2, 0, k); blink(glow(b, b.lamp, 80, ...GREEN), t + .6 + i * .2, t + 4, .5); el(g, "ctr", { left: 0, top: 426, width: 280, fontSize: 50, fontWeight: 800, color: "#fff" }, n); pop(g, t + .05 + i * .125); });
  words(s, "FRDM-MCX", 385, 56, 0, { color: "#c9f0ea" });
});
// ================================================================ install
part(2, LIGHT, (s, t) => {
  words(s, { ja: "URLを貼って<br><b>INSTALL</b>", en: "Paste one URL,<br><b>INSTALL</b>" }, 185, 118, 0, ink, "big dark");
  const a = box(s, 60, 520, 960, 250); el(a, "", { left: 40, top: 30, fontSize: 36, fontWeight: 700, color: "#4d6667" }, "Additional boards manager URLs");
  const f = el(a, "", { left: 40, top: 100, width: 880, height: 104, border: "5px solid #00979d", borderRadius: "10px", lineHeight: "94px", paddingLeft: 22, fontFamily: MONO, fontSize: 32, whiteSpace: "nowrap", overflow: "hidden" }); setHTML(f, -1, ""); setHTML(f, t + .5, "https://raw.githubusercontent.com/tedd…"); sfx(t + .5, "key");
  const b = box(s, 60, 810, 960, 380); el(b, "", { left: 44, top: 34, fontSize: 60, fontWeight: 800, whiteSpace: "nowrap" }, "NXP FRDM MCX Series"); el(b, "", { left: 44, top: 116, fontSize: 38, color: "#556" }, "by Tedd OKANO");
  const q = el(b, "btn", { left: 44, top: 220, width: 460, height: 116, lineHeight: "116px", fontSize: 52, borderRadius: "58px" }); setHTML(q, -1, "INSTALL"); setHTML(q, t + 2.5, "✓ INSTALLED"); anim(q, { s: .88 }, t + 1.25, .08); anim(q, { s: 1 }, t + 1.35, .2); sfx(t + 1.25, "click"); sfx(t + 2.5, "done");
  const bar = el(b, "", { left: 550, top: 266, width: 0, height: 24, background: "#00a08a", borderRadius: "12px" }); base(bar, { w: 0 }); anim(bar, { w: 360 }, t + 1.5, 1, "lin");
  ["macOS", "Windows", "Linux"].forEach((n, i) => pop(el(s, "ctr", { left: 60 + i * 327, top: 1240, width: 306, height: 130, lineHeight: "130px", borderRadius: "26px", background: "#fff", fontSize: 50, fontWeight: 800, color: "#1f7d3a" }, n), t + 2.6 + i * .125, null));
});
// ================================================================ closing; the last picture leads back to the first
part(3, DARK, (s, t) => {
  words(s, { ja: "あなたのFRDMも、<br><b>Arduino</b>に。", en: "Make your FRDM<br>an <b>Arduino.</b>" }, 200, JA ? 102 : 108, 0);
  const k = 5.2, b = board(s, "A153", 170, 560, k); blink(glow(b, b.lamp, 115, ...GREEN), t, t + 9, 0.5); lights(b, -9); const c = box(s, 525, 556, 450, 500, { borderRadius: "28px" }); qr(c, 40, 40, 10); el(c, "ctr", { left: 0, top: 428, width: 450, fontSize: 40, fontWeight: 800, color: "#00797f" }, L({ ja: "入門チュートリアル", en: "Tutorial" }));
  const f = el(s, "", { left: 90, top: 1085, width: 900, height: 132, background: "#fff", borderRadius: "66px", lineHeight: "132px", paddingLeft: 130, fontSize: 60, fontWeight: 800, color: "#12302f", whiteSpace: "nowrap" }), name = "mcx-arduino-core";
  el(s, "", { left: 128, top: 1119, width: 64, height: 64 }, '<svg width="64" height="64" fill="none" stroke="#00797f" stroke-width="8" stroke-linecap="round"><circle cx="27" cy="27" r="19"/><path d="M42 42l15 15"/></svg>');
  for (let i = 0; i <= name.length; i++) setHTML(f, i ? t + .6 + i * .06 : -1, name.slice(0, i)); sfx(t + .66, "key"); sfx(t + 1.1, "key"); sfx(t + 1.6, "done");
  words(s, { ja: "ケーブル1本で、今日から。", en: "One cable. Start today." }, 1255, 66, t + 1.8, { color: "#ffd34d" });
  words(s, { ja: "無料・オープンソース。個人が始めたコミュニティの<br>プロジェクトです。ArduinoやNXPの製品ではありません。", en: "Free and open source. An independent community<br>project, not a product of Arduino or NXP." }, 1365, 34, 0, { fontWeight: 600, color: "#9fc6c0", lineHeight: "1.45" });
}, true);
music();
