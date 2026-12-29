// What this package is, in about a minute and a half, for people who have not heard of it.
// It shows only what is in the released versions, so that it can stay on YouTube for long.
const NAMES = ["A153", "A156", "N947", "N236", "C444"];
const box = (s, x, y, w, h, css = {}) => el(s, "card abs", { left: x, top: y, width: w, height: h, overflow: "hidden", ...css });
const put = (e, t, dy = 40, sound = "pop") => { base(e, { o: 0, y: dy }); anim(e, { o: 1, y: 0 }, t, 0.45, "out"); if (sound) sfx(t + 0.05, sound); };
const chapter = (ja, en) => chapters.push([T, L({ ja, en })]);
const heading = (s, o, y = 40) => el(s, "ctr h1", { left: 0, top: y, width: 1920, fontSize: 62, color: "#00797f" }, L(o));

// ================================================================ hook
{
  const s = scene(); anim(s, { o: 1 }, 0, 0.01);
  NAMES.forEach((n, i) => { const k = 3.4, b = board(s, n, 150 + i * 350, 330, k), g = glow(b, b.lamp, 70, ...GREEN); base(b.g, { y: 700 }); anim(b.g, { y: 0 }, 0.3 + i * 0.16, 0.7, "back"); sfx(0.5 + i * 0.16, "pop"); blink(g, 1.9 + i * 0.2, 9, 1); });
  const a = el(s, "ctr h1", { left: 0, top: 70, width: 1920, fontSize: JA ? 92 : 96 }, L({ ja: "いつものArduinoを、NXPのボードで。", en: "The Arduino you know, on NXP boards." })); base(a, { o: 0, y: 30 }); anim(a, { o: 1, y: 0 }, 1.2, 0.6, "out");
  const b = el(s, "ctr", { left: 0, top: 215, width: 1920, fontSize: 44, fontWeight: 700, color: "#00797f" }, "mcx-arduino-core"); base(b, { o: 0 }); show(b, 1.8);
  cap({ ja: "NXPの<b>FRDMボード</b>が、そのまま<b>Arduino</b>として使えます。", en: "NXP's <b>FRDM boards</b>, used just like an <b>Arduino</b>." }, null, 6);
  leave(s);
}
// ================================================================ the same sketch
chapter("いつものスケッチが動く", "Your sketches run");
{
  const s = scene(); enter(s); const t = T, up = t + 3.6;
  sketch(s, [60, 60, 900, 690], ["void setup() {", "  pinMode(LED_BUILTIN, OUTPUT);", "}", "", "void loop() {", "  digitalWrite(LED_BUILTIN, LOW);", "  delay(500);", "  digitalWrite(LED_BUILTIN, HIGH);", "  delay(500);", "}"], 32);
  const c = box(s, 1080, 60, 780, 690), b = board(c, "A153", 190, 64, 7.4), g = glow(b, b.lamp, 130, ...GREEN); base(plug(b), { y: 0 }); lights(b, -9); blink(g, up + 1.2, up + 14, 1);
  const a = el(s, "ctr", { left: 965, top: 350, width: 110, height: 110, borderRadius: "50%", background: "#00797f", zIndex: 4 }, '<svg width="110" height="110"><path d="M28 55h52m-20-20l20 20-20 20" fill="none" stroke="#fff" stroke-width="10" stroke-linecap="round" stroke-linejoin="round"/></svg>'); base(a, { o: 0, s: 0.6 }); anim(a, { o: 1, s: 1 }, t + 1, 0.4, "back"); anim(a, { s: 0.85 }, up, 0.1); anim(a, { s: 1 }, up + 0.12, 0.2); sfx(up, "click");
  const ok = el(s, "tag", { left: 1280, top: 640, height: 76, fontSize: 36, background: "#1f9d45" }, "Done uploading."); base(ok, { o: 0 }); show(ok, up + 1.1); hide(ok, up + 3.6); sfx(up + 1.1, "done");
  cap({ ja: "書き方は、いつもの<b>Arduino</b>と同じ。", en: "Write the same <b>Arduino</b> sketches as always." }, null, 3.4);
  cap({ ja: "<b>Arduino IDE</b>のボタン1つで、ボードに書き込めます。", en: "One button in the <b>Arduino IDE</b> puts them on the board." }, null, 5.6);
  leave(s);
}
// ================================================================ what it can do
chapter("できること", "What it can do");
{
  const s = scene(); enter(s); const t = T; heading(s, { ja: "光る・鳴る・測る・動かす", en: "Light, sound, sensors, motion" }, 26);
  const W = 590, X = [50, 665, 1280], tile = (i, name, f) => { const c = box(s, X[i % 3], 128 + Math.floor(i / 3) * 336, W, 316); f(c); el(c, "", { left: 24, top: 254, fontSize: 30, fontWeight: 800, whiteSpace: "nowrap" }, L(name)); put(c, t + 0.3 + i * 0.55); };
  const k = track([[t, .1], [t + 3, .95], [t + 5.5, .15], [t + 8.5, .9], [t + 12, .2]]);
  tile(0, { ja: "つまみで明るさを変える", en: "A knob for the brightness" }, (c) => bench(c, [10, 6, 570, 246], [-74, 24, 122, 54], { knob: k, led: k }, BENCH, "left"));
  tile(1, { ja: "音を鳴らす", en: "Sounds and tunes" }, (c) => bench(c, [10, 6, 570, 246], [28, 17, 92, 45], { buzzer: (x) => ((x - t) % 0.8 < 0.45 ? 1 : 0) }, BENCH, "right"));
  tile(2, { ja: "温度や明るさを測る", en: "Read sensors" }, (c) => { const lines = [], f = track([[t + 2, 24.3], [t + 8, 31.2]]); for (let a = 0; a < 14; a += .5) lines.push([t + a, f(t + a).toFixed(2) + " °C"]); monitor(c, [24, 20, 542, 222], lines, 4); });
  tile(3, { ja: "サーボモーターを動かす", en: "Drive servo motors" }, (c) => { c.insertAdjacentHTML("beforeend", '<svg style="left:0;top:0" width="590" height="250"><rect x="190" y="110" width="210" height="120" rx="10" fill="#2d6cb5"/><rect x="160" y="140" width="270" height="22" rx="5" fill="#245796"/><circle cx="345" cy="110" r="30" fill="#e9e9e6" stroke="#aaa" stroke-width="3"/><g class="arm"><rect x="-14" y="-88" width="28" height="104" rx="14" fill="#fff" stroke="#888" stroke-width="3"/><circle r="8" fill="#888"/></g></svg>'); const a = c.querySelector(".arm"); extra.push((x) => a.setAttribute("transform", `translate(345 110) rotate(${-80 + 160 * k(x)})`)); });
  tile(4, { ja: "小さな画面に表示する", en: "Show it on a small display" }, (c) => { const d = el(c, "", { left: 130, top: 26, width: 330, height: 206, background: "#0a1220", borderRadius: "10px", border: "10px solid #1769aa", color: "#8fe3ff", fontFamily: "Menlo,monospace", fontSize: 44, textAlign: "center", lineHeight: "1.5", whiteSpace: "pre", paddingTop: 22 }); extra.push((x) => { const v = Math.max(0, x - t); d.textContent = `Hello!\n${(24 + v / 3).toFixed(1)}°C`; }); });
  tile(5, { ja: "ネットワークにつなぐ", en: "Get on the network" }, (c) => { el(c, "", { left: 24, top: 20, width: 542, height: 44, background: "#dfe7e7", borderRadius: "10px 10px 0 0", fontSize: 24, lineHeight: "44px", paddingLeft: 20, color: "#334" }, "http://192.168.1.23"); const p = el(c, "", { left: 24, top: 64, width: 542, height: 176, background: "#f7fafa", fontFamily: "Menlo,monospace", fontSize: 34, lineHeight: "1.6", padding: "26px 24px", whiteSpace: "pre" }); extra.push((x) => { p.textContent = `A2 reads ${Math.round(k(Math.floor(x)) * 1023)}\nup for ${Math.max(0, Math.floor(x - t)) + 81} s`; }); });
  cap({ ja: "LEDも、音も、センサーも、サーボも。", en: "LEDs, sounds, sensors and servos." }, null, 5);
  cap({ ja: "UNO向けの<b>スケッチやライブラリ</b>も、たくさん動きます。", en: "Many <b>sketches and libraries</b> made for UNO work too." }, null, 5);
  leave(s);
}
// ================================================================ libraries
{
  const s = scene(); enter(s); const t = T, col = (x, title, names, color, d) => { const c = box(s, x, 50, 860, 710); el(c, "ctr", { left: 0, top: 30, width: 860, fontSize: 44, fontWeight: 800, color }, L(title)); put(c, t + d); names.forEach((n, i) => { const e = el(c, "ctr", { left: 50 + (i % 2) * 390, top: 128 + Math.floor(i / 2) * 136, width: 370, height: 112, lineHeight: "112px", background: color, color: "#fff", borderRadius: "18px", fontSize: 32, fontWeight: 700, whiteSpace: "nowrap" }, n); base(e, { o: 0, s: .7 }); anim(e, { o: 1, s: 1 }, t + d + .4 + i * .16, .3, "back"); }); };
  col(70, { ja: "はじめから入っている", en: "Included" }, ["Servo", "EEPROM", "MsTimer2", "TimerOne", "mcxTicker", "WDT", "mcxRCServo", "MCXEthernet"], "#00797f", .1);
  col(990, { ja: "ライブラリマネージャーから", en: "From the Library Manager" }, ["ArduinoJson", "LiquidCrystal", "Adafruit SSD1306", "U8g2", "Ethernet", "PubSubClient", "Adafruit sensors", "SD"], "#b84700", .9);
  cap({ ja: "よく使うものは<b>はじめから入っています</b>。<br>定番のライブラリも、IDEから足せます。", en: "The common ones are <b>included</b>.<br>Add well-known libraries from the IDE." }, null, 6.4);
  leave(s);
}
// ================================================================ install
chapter("始めるのは簡単", "Easy to start");
{
  const s = scene(); enter(s); const t = T, url = "https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json";
  heading(s, { ja: "URLを1つ貼って、INSTALL", en: "Paste one URL, click INSTALL" }, 30);
  const a = box(s, 90, 150, 1740, 200); el(a, "", { left: 40, top: 24, fontSize: 32, fontWeight: 700, color: "#4d6667" }, "Additional boards manager URLs"); const f = el(a, "", { left: 40, top: 82, width: 1660, height: 76, background: "#fff", border: "4px solid #00979d", borderRadius: "8px", lineHeight: "68px", paddingLeft: 20, fontFamily: "Menlo,monospace", fontSize: 29, whiteSpace: "nowrap" }); extra.push((x) => { f.textContent = x > t + 1.4 ? url : ""; }); sfx(t + 1.4, "key");
  const b = box(s, 90, 390, 1000, 350); el(b, "", { left: 44, top: 34, fontSize: 46, fontWeight: 800 }, "NXP FRDM MCX Series"); el(b, "", { left: 44, top: 100, fontSize: 32, color: "#556" }, "by Tedd OKANO"); const q = el(b, "btn", { left: 44, top: 200, width: 330, height: 90, lineHeight: "90px", fontSize: 40, borderRadius: "45px" }, "INSTALL"); setHTML(q, -1, "INSTALL"); setHTML(q, t + 5.4, "✓ INSTALLED"); anim(q, { s: .9 }, t + 3.6, .1); anim(q, { s: 1 }, t + 3.75, .2); sfx(t + 3.6, "click"); sfx(t + 5.4, "done");
  const bar = el(b, "", { left: 410, top: 236, width: 0, height: 18, background: "#00a08a", borderRadius: "9px" }); base(bar, { w: 0 }); anim(bar, { w: 540 }, t + 3.8, 1.5, "lin");
  const c = box(s, 1130, 390, 700, 350); ["macOS", "Windows", "Linux"].forEach((n, i) => { const e = el(c, "", { left: 60, top: 40 + i * 92, fontSize: 48, fontWeight: 800, whiteSpace: "nowrap" }, `<span style="position:static;color:#1f9d45">✓</span>&nbsp; ${n}`); base(e, { o: 0, x: 30 }); anim(e, { o: 1, x: 0 }, t + 5.8 + i * .3, .3, "out"); });
  put(a, t + .1); put(b, t + .5); put(c, t + .9);
  cap({ ja: "Arduino IDEに<b>URLを1つ</b>貼って、INSTALLを押すだけ。", en: "Paste <b>one URL</b> into the Arduino IDE, and click INSTALL." }, null, 5.6);
  cap({ ja: "書き込みのツールも、いっしょに入ります。<br><small>（FRDM-MCXC444だけは、NXPのLinkServerも入れます）</small>", en: "The upload tool comes with it.<br><small>(FRDM-MCXC444 also needs NXP's LinkServer)</small>" }, null, 5.6);
  leave(s);
}
// ================================================================ debugger
{
  const s = scene(); enter(s); const t = T, stop = t + 2.4, value = (x) => (x < stop ? "" : x < stop + 2 ? 41 : 42);
  const c = sketch(s, [60, 60, 1080, 690], ["int count = 0;", "", "void loop() {", "  count++;", "  Serial.print(\"count = \");", "  Serial.println(count);", "  delay(500);", "}"], 36, [[stop, 4], [stop + 2, 5]]); const step = 53, top = (690 - 8 * step) / 2;
  const dot = el(c, "", { left: 6, top: top + 3 * step + 15, width: 24, height: 24, borderRadius: "50%", background: "#e8332a" }); base(dot, { o: 0, s: 2 }); anim(dot, { o: 1, s: 1 }, t + 1, .3, "out"); sfx(t + 1, "click");
  const v = box(s, 1190, 60, 670, 330); el(v, "", { left: 36, top: 28, fontSize: 32, fontWeight: 700, color: "#4d6667" }, "VARIABLES"); const n = el(v, "", { left: 60, top: 116, fontFamily: "Menlo,monospace", fontSize: 72, fontWeight: 700 }); extra.push((x) => { n.innerHTML = value(x) === "" ? "" : `count = <span style="position:static;color:#d62828">${value(x)}</span>`; }); sfx(stop, "tick"); sfx(stop + 2, "tick");
  const w = box(s, 1190, 430, 670, 320); board(w, "N947", 60, 26, 2.45); el(w, "", { left: 250, top: 70, fontSize: 42, fontWeight: 800, lineHeight: "1.5" }, L({ ja: "追加の道具は<br>要りません", en: "No extra<br>hardware" })); el(w, "", { left: 250, top: 222, fontSize: 24, color: "#4d6667", lineHeight: "1.4" }, L({ ja: "N236とC444では、NXPの<br>LinkServerを使います", en: "N236 and C444 use NXP's<br>LinkServer for this" }));
  cap({ ja: "動いているスケッチを<b>途中で止めて</b>、<br>変数の中身を見ることもできます。", en: "You can also <b>stop a running sketch</b><br>and look inside its variables." }, null, 7);
  leave(s);
}
// ================================================================ boards
chapter("5枚のボード", "Five boards");
{
  const s = scene(); enter(s); const t = T; heading(s, { ja: "どれか1枚から", en: "Start with any one of them" }, 24);
  const has = { A153: { ja: "温度センサー", en: "Temperature sensor" }, A156: { ja: "温度センサー", en: "Temperature sensor" }, N947: { ja: "Ethernet<br>温度センサー", en: "Ethernet<br>Temperature sensor" }, N236: { ja: "加速度センサー", en: "Accelerometer" }, C444: { ja: "加速度センサー", en: "Accelerometer" } };
  NAMES.forEach((n, i) => { const c = box(s, 45 + i * 370, 124, 350, 640); board(c, n, 92, 40, 3.15); el(c, "ctr", { left: 0, top: 416, width: 350, fontSize: 32, fontWeight: 800 }, "FRDM-MCX" + n); el(c, "ctr", { left: 0, top: 466, width: 350, fontSize: 25, color: "#4d6667", fontWeight: 600 }, n === "C444" ? "Cortex-M0+" : "Cortex-M33"); el(c, "ctr", { left: 0, top: 516, width: 350, fontSize: 28, lineHeight: "1.5", fontWeight: 700, color: "#00797f" }, L(has[n])); put(c, t + .3 + i * .3); });
  cap({ ja: "ピンの並びは<b>UNOと同じ</b>。<br>ただし信号は<b>3.3V</b>です。5Vはつながないでください。", en: "The headers are laid out <b>like UNO's</b>, but the pins<br>are <b>3.3 V</b>: never connect 5 V signals." }, null, 6.4);
  leave(s);
}
// ================================================================ closing
chapter("はじめよう", "Get started");
{
  const s = scene(); enter(s); const t = T, a = box(s, 90, 60, 760, 690); const m = 11, Q = QR[LANG].length * m; el(a, "ctr", { left: 0, top: 36, width: 760, fontSize: 46, fontWeight: 800, color: "#00797f" }, L({ ja: "入門チュートリアル", en: "The tutorial" })); qr(a, (760 - Q) / 2, 130, m); el(a, "ctr", { left: 0, top: 590, width: 760, fontSize: 28, fontWeight: 700, fontFamily: "Menlo,monospace" }, REPO);
  const row = (i, icon, x, sub) => { const r = box(s, 900, 60 + i * 236, 930, 218); el(r, "", { left: 40, top: 48, fontSize: 84 }, icon); el(r, "", { left: 180, top: 42, fontSize: 46, fontWeight: 800, whiteSpace: "nowrap" }, L(x)); el(r, "", { left: 180, top: 118, fontSize: 28, fontWeight: 600, color: "#4d6667", whiteSpace: "nowrap" }, L(sub)); put(r, t + .7 + i * .5); };
  row(0, "🎬", { ja: "6分の入門の動画", en: "A 6-minute video" }, { ja: "インストールから、LEDが光るまで", en: "From installing to a blinking LED" });
  row(1, "🎮", { ja: "MCX Playground", en: "MCX Playground" }, { ja: "ボードがなくても、ブラウザーで試せます", en: "Try it in the browser, with no board" });
  row(2, "💚", { ja: "無料・オープンソース", en: "Free and open source" }, { ja: "個人が始めた、コミュニティのプロジェクト（MIT）", en: "An independent community project (MIT)" });
  put(a, t + .2);
  cap({ ja: "無料の<b>オープンソース</b>です。リンクは説明欄にあります。", en: "It is free and <b>open source</b>. The links are in the description." }, null, 5);
  cap({ ja: "さあ、次は何を作りましょう？", en: "So, what will you make?" }, null, 3.6);
}
{ // quiet music under it all: four chords, eight notes each
  const chords = [[261.6, 329.6, 392, 523.3], [220, 261.6, 329.6, 440], [174.6, 261.6, 349.2, 440], [196, 246.9, 392, 493.9]], order = [0, 1, 2, 3, 2, 1, 2, 1], beat = 0.3;
  for (let i = 0; i * beat < T - 1.5; i++) { const c = chords[Math.floor(i / 8) % 4]; sounds.push([+(0.4 + i * beat).toFixed(3), ["soft", c[order[i % 8]], 0.55, 0.045]]); if (i % 8 === 0) sounds.push([+(0.4 + i * beat).toFixed(3), ["soft", c[0] / 2, 2.2, 0.06]]); }
}
