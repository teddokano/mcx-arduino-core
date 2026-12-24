// The Arduino IDE's window, drawn: 1560 x 860. Words and colours follow Arduino IDE 2.3 in English, its default.
const cam = document.getElementById("cam");
const ide = el(cam, "", {}, ""); ide.id = "ide";
const T_BAR = 68, BODY = 132, STATUS = 832, SIDE = 60;
const R = (x, y, w, h, bg, css = {}, html = "", cls = "") => el(ide, cls, { left: x, top: y, width: w, height: h, background: bg, ...css }, html);

R(0, 0, 1560, 34, "#f3f3f3");
const winTitle = R(0, 0, 1560, 34, "none", { textAlign: "center", lineHeight: "34px", fontSize: 17, color: "#444" }, "sketch_dec24a | Arduino IDE");
["–", "□", "×"].forEach((c, i) => R(1420 + i * 46, 0, 46, 34, "none", { textAlign: "center", lineHeight: "32px", fontSize: 20, color: "#666" }, c));
R(0, 34, 1560, 34, "#fbfbfb");
const MB = {};
[["File", 10, 52], ["Edit", 64, 52], ["Sketch", 118, 72], ["Tools", 192, 64], ["Help", 258, 58]].forEach(([n, x, w]) => {
  MB[n] = { x: x + w / 2, y: 51, left: x, e: R(x, 36, w, 30, "none", { textAlign: "center", lineHeight: "30px", fontSize: 19, color: "#222" }, n, "mb") };
});
R(0, T_BAR, 1560, 64, "#006d70");
const svg = (x, y, w, h, inner) => R(x, y, w, h, "none", {}, `<svg style="left:0;top:0" width="${w}" height="${h}" fill="none" stroke-linecap="round" stroke-linejoin="round">${inner}</svg>`);
const UP = { x: 94, y: 100 }, MON = { x: 1522, y: 100 };
svg(20, 78, 44, 44, '<circle cx="22" cy="22" r="21" fill="#7fcbcd"/><path d="M13 23l6 6 12-14" stroke="#004f54" stroke-width="3.5"/>');
const upBtn = svg(72, 78, 44, 44, '<circle cx="22" cy="22" r="21" fill="#7fcbcd"/><path d="M12 22h20m-8-8l8 8-8 8" stroke="#004f54" stroke-width="3.5"/>');
svg(124, 78, 44, 44, '<circle cx="22" cy="22" r="21" fill="#7fcbcd"/><path d="M19 12l14 8-14 9z" stroke="#004f54" stroke-width="3"/><circle cx="16" cy="29" r="5" stroke="#004f54" stroke-width="3" fill="#7fcbcd"/>');
R(186, 80, 420, 40, "#fff");
const boardBox = R(204, 80, 380, 40, "none", { lineHeight: "40px", fontSize: 19, color: "#333" }, "Select Board");
svg(570, 92, 22, 16, '<path d="M4 5l7 7 7-7" stroke="#444" stroke-width="3"/>');
svg(1446, 82, 40, 36, '<path d="M3 20h6l5-14 8 25 6-18 3 7h5" stroke="#fff" stroke-width="3.2"/>');
svg(1500, 80, 46, 42, '<circle cx="23" cy="19" r="9.5" stroke="#fff" stroke-width="3.5"/><circle cx="23" cy="19" r="2.8" fill="#fff"/><path d="M16 26l-7 8" stroke="#fff" stroke-width="3.5"/><g fill="#fff"><circle cx="6" cy="19" r="2"/><circle cx="39" cy="19" r="2"/><circle cx="45" cy="19" r="2"/></g>');

R(0, BODY, SIDE, STATUS - BODY, "#ecf1f1");
const IC = [168, 236, 304, 372, 440], G = 'stroke="#9fb3b3" stroke-width="3"';
svg(12, IC[0] - 18, 36, 36, `<path d="M3 7h11l4 5h15v19H3z" ${G}/>`);
const bmIcon = svg(12, IC[1] - 18, 36, 36, `<rect x="6" y="6" width="27" height="24" rx="3" ${G}/><path d="M2 13h9M2 22h9M17 22h10" ${G}/><rect x="3" y="10" width="8" height="6" fill="#ecf1f1" ${G}/>`);
svg(12, IC[2] - 18, 36, 36, `<path d="M4 5h6v26H4zM13 5h6v26h-6zM22 8l5-2 6 24-5 2z" ${G}/>`);
svg(12, IC[3] - 18, 36, 36, `<path d="M14 6l17 11-17 11z" ${G}/><circle cx="10" cy="27" r="5" fill="#ecf1f1" ${G}/>`);
svg(12, IC[4] - 18, 36, 36, `<circle cx="15" cy="15" r="10" ${G}/><path d="M23 23l9 9" ${G}/>`);
R(SIDE, BODY, 1500, 40, "#ecf1f1");
// The editor is one layer, moved right when the Boards Manager is open
const editor = R(SIDE, BODY, 1500, STATUS - BODY, "none");
const tab = el(editor, "", { left: 0, top: 0, width: 230, height: 40, background: "#fff", lineHeight: "40px", paddingLeft: 18, fontSize: 18 }, "sketch_dec24a.ino");
el(editor, "", { left: 0, top: 40, width: 1500, height: 660, background: "#fff" });
const lineHL = el(editor, "", { left: 54, top: 52, width: 900, height: 29, background: "#fff0a8", borderRadius: "5px" });
base(lineHL, { o: 0 });
const codeEl = el(editor, "code", { left: 0, top: 52, width: 1500, height: 620 });
R(0, STATUS, 1560, 28, "#006d70");
const status = R(0, STATUS, 1536, 28, "none", { textAlign: "right", color: "#fff", fontSize: 16, lineHeight: "28px" }, "");

const esc = (s) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;");
function paint(s) {
  return esc(s).replace(/(\/\/.*$)|("[^"]*")|\b(void|int|HIGH|LOW|OUTPUT|LED_BUILTIN)\b|\b(setup|loop|pinMode|digitalWrite|delay|begin|print|println|Serial)\b|\b(\d+)\b/g,
    (m, c, q, k, f, n) => `<span class="${c ? "c" : q ? "s" : k ? "k" : f ? "f" : "p"}">${m}</span>`);
}
function codeHTML(lines, sel = false) {
  return lines.map((l, i) => `<div class="ln" style="top:${i * 29}px">${i + 1}</div><div class="tx" style="top:${i * 29}px"><span class="${sel ? "sel" : ""}">${paint(l) || " "}</span></div>`).join("");
}
const EMPTY = ["void setup() {", "  // put your setup code here, to run once:", "", "}", "", "void loop() {", "  // put your main code here, to run repeatedly:", "", "}"];
const BLINK = (ms, on, off) => ["void setup() {", "  pinMode(LED_BUILTIN, OUTPUT);", "}", "", "void loop() {",
  `  digitalWrite(LED_BUILTIN, LOW);   // ${on}`, `  delay(${ms});`, `  digitalWrite(LED_BUILTIN, HIGH);  // ${off}`, `  delay(${ms});`, "}"];
const HELLO = ["int count = 0;", "", "void setup() {", "  Serial.begin(115200);", "}", "", "void loop() {", '  Serial.print("Hello! ");', "  Serial.println(count);", "  count++;", "  delay(1000);", "}"];

// ---- the Boards Manager
const bm = R(SIDE, BODY, 400, STATUS - BODY, "#f7f9f9", { borderRight: "1px solid #cfd8d8" });
base(bm, { o: 0 });
el(bm, "", { left: 20, top: 14, fontSize: 17, color: "#444" }, "BOARDS MANAGER");
el(bm, "", { left: 20, top: 44, width: 360, height: 38, background: "#fff", border: "2px solid #00979d" });
const bmFind = el(bm, "", { left: 32, top: 44, lineHeight: "38px", fontSize: 19, color: "#999" }, "Filter your search...");
const bmList = el(bm, "", { left: 0, top: 96, width: 400, height: 600 });
base(bmList, { o: 0 });
const VERSION = "●.●.●"; // no real number, so that the video does not age with each release
function entry(y, title, by, desc, ver) {
  const e = el(bmList, "", { left: 0, top: y, width: 398, height: 236, borderTop: "1px solid #c9d3d3" });
  el(e, "", { left: 20, top: 14, fontSize: 21, fontWeight: 700, color: "#33474a" }, title);
  const b = el(e, "", { left: 20, top: 44, fontSize: 18, color: "#556" }, by);
  el(e, "", { left: 20, top: 74, fontSize: 16, lineHeight: "22px", color: "#556" }, desc);
  const v = el(e, "", { left: 20, top: 178, width: 100, height: 38, border: "1px solid #b9c5c5", background: "#fff", lineHeight: "36px", paddingLeft: 12, fontSize: 18 }, ver);
  const i = el(e, "btn", { left: 134, top: 178, width: 130 }, "INSTALL");
  return { e, b, v, i };
}
entry(0, "Zephyr Community Boards", "by Arduino", "Boards included in this package:\nNXP FRDM MCXN947, NXP FRDM\nRW612, Renesas RA8D1 EK", VERSION);
const ours = entry(250, "NXP FRDM MCX Series", "by Tedd OKANO", "Boards included in this package:\nFRDM-MCXA153 (mcx-arduino-core),\nFRDM-MCXN947 (mcx-arduino-core)...", VERSION);
const VERBOX = { x: SIDE + 20, y: BODY + 96 + 250 + 178, w: 100, h: 38 };
const OURS = { x: SIDE + 10, y: BODY + 96 + 254, w: 382, h: 226 }, INSTALL = { x: SIDE + 199, y: BODY + 96 + 250 + 197 };

// ---- the panel at the bottom: the output or the Serial Monitor
const PY = 500;
const panel = R(SIDE, PY, 1500, STATUS - PY, "#fff", { borderTop: "2px solid #c5cfd0" });
base(panel, { o: 0 });
el(panel, "", { left: 0, top: 0, width: 1500, height: 40, background: "#ecf1f1" });
const tabOut = el(panel, "", { left: 18, top: 0, lineHeight: "40px", fontSize: 18 }, "Output");
const tabMon = el(panel, "", { left: 104, top: 0, lineHeight: "40px", fontSize: 18 }, "Serial Monitor");
base(tabMon, { o: 0 });
const tabLine = el(panel, "", { left: 18, top: 36, width: 60, height: 4, background: "#00979d" });
const outBars = el(panel, "", { left: 22, top: 60, width: 900, height: 200 });
[560, 700, 430].forEach((w, i) => el(outBars, "", { left: 0, top: i * 30, width: w, height: 13, borderRadius: "7px", background: "#dbe4e4" }));
const mon = el(panel, "", { left: 0, top: 40, width: 1500, height: STATUS - PY - 40, background: "#fff" });
el(mon, "", { left: 0, top: 0, width: 1500, height: 54, background: "#ecf1f1" });
el(mon, "", { left: 14, top: 8, width: 1090, height: 38, background: "#fff", border: "1px solid #c5cfd0", lineHeight: "36px", paddingLeft: 12, fontSize: 17, color: "#999" }, "Message (Enter to send message to 'FRDM-MCXA153 (mcx-arduino-core)' on 'COM3')");
el(mon, "", { left: 1120, top: 8, width: 160, height: 38, background: "#fff", border: "1px solid #c5cfd0", lineHeight: "36px", paddingLeft: 12, fontSize: 17 }, "New Line       ▾");
const baud = el(mon, "", { left: 1296, top: 8, width: 186, height: 38, background: "#fff", border: "1px solid #c5cfd0", lineHeight: "36px", paddingLeft: 12, fontSize: 17 }, "9600 baud       ▾");
const BAUD = { x: SIDE + 1296 + 93, y: PY + 40 + 27 };
const monText = el(mon, "code", { left: 20, top: 64, width: 900, height: 230, fontSize: 21 });
base(mon, { o: 0 });
const baudList = el(ide, "menu", { left: SIDE + 1296, top: PY - 162, width: 186, height: 220 });
["57600 baud", "74880 baud", "115200 baud", "230400 baud", "250000 baud", "500000 baud"].forEach((b, i) => el(baudList, "mi b" + i, { top: 6 + i * 34, padding: "0 12px", fontSize: 17 }, b));
base(baudList, { o: 0 });
const BAUD2 = { x: SIDE + 1370, y: PY - 162 + 6 + 2 * 34 + 16 };

// ---- notifications, at the bottom right
function toast(text) {
  const e = R(1130, 756, 410, 58, "#fff", { border: "1px solid #aab8b8", borderRadius: "6px", boxShadow: "0 4px 16px rgba(0,0,0,.25)" });
  el(e, "", { left: 18, top: 15, width: 28, height: 28, borderRadius: "50%", background: "#00878f", color: "#fff", textAlign: "center", lineHeight: "28px", fontWeight: 700, fontSize: 19 }, "i");
  el(e, "", { left: 62, top: 0, lineHeight: "56px", fontSize: 20 }, text);
  base(e, { o: 0 });
  return e;
}
const tCompile = toast("Compiling sketch..."), tUpload = toast("Uploading..."), tDone = toast("Done uploading.");
const tInst = toast("Successfully installed platform NXP FRDM ...");
[tCompile, tUpload].forEach((e) => { const b = el(e, "", { left: 0, bottom: 0, height: 5, width: 0, background: "#00979d" }); e.bar = b; });

// ---- Preferences
const shade = R(0, 0, 1560, 860, "rgba(0,0,0,.32)");
base(shade, { o: 0 });
const dlg = R(300, 130, 960, 610, "#f7f9f9", { borderRadius: "6px", boxShadow: "0 10px 40px rgba(0,0,0,.4)" });
base(dlg, { o: 0 });
const D = (x, y, h, css = {}) => el(dlg, "", { left: x, top: y, fontSize: 19, color: "#33474a", ...css }, h);
D(34, 26, "Preferences", { fontSize: 23 }); D(912, 20, "×", { fontSize: 30 });
D(34, 116, "", { width: 890, height: 2, background: "#33474a" });
D(390, 78, "Settings", { background: "#f7f9f9", border: "2px solid #33474a", borderBottom: "none", width: 104, height: 40, textAlign: "center", lineHeight: "36px" });
D(510, 84, "Network");
D(40, 144, "Sketchbook location:");
D(40, 172, "", { width: 700, height: 34, background: "#fff" }); D(764, 170, "BROWSE", {}).className = "btn"; dlg.lastChild.style.cssText += "width:130px;color:#fff;font-size:18px";
[["Editor font size:", "14"], ["Interface scale:", "Automatic   100 %"], ["Theme:", "Light"], ["Language:", "English"], ["Show verbose output during", "□ compile   □ upload"], ["Compiler warnings", "None"]].forEach(([a, b], i) => {
  D(40, 222 + i * 34, a); D(330, 222 + i * 34, b, { background: i === 4 ? "none" : "#fff", padding: "2px 14px", minWidth: 90 });
});
D(40, 462, "Additional boards manager URLs:", { fontWeight: 400 });
D(340, 456, "", { width: 510, height: 36, background: "#fff", border: "1px solid #c5cfd0" });
const urlText = D(350, 456, "", { lineHeight: "34px", width: 492, height: 34, overflow: "hidden", fontSize: 17 });
D(864, 456, "❐", { width: 56, textAlign: "center" }).className = "btn"; dlg.lastChild.style.cssText += "color:#fff;height:36px;line-height:34px";
D(650, 540, "CANCEL", { width: 130, height: 40, lineHeight: "36px", border: "2px solid #00797f", borderRadius: "22px", textAlign: "center", color: "#00797f", fontWeight: 700, fontSize: 18 });
D(800, 540, "OK").className = "btn"; dlg.lastChild.style.cssText += "width:110px;color:#fff;font-size:18px;height:40px;line-height:40px";
const URLF = { x: 300 + 595, y: 130 + 474 }, OKB = { x: 300 + 855, y: 130 + 560 };

// ---- menus
const over = el(cam, "", { position: "absolute", left: 0, top: 0 }); over.id = "over";
function menu(x, y, w, items) {
  const e = el(over, "menu", { left: x, top: y, width: w });
  let h = 7;
  const at = [];
  items.forEach((it) => {
    if (it === "-") { el(e, "ms", { top: h + 5 }); h += 11; at.push(null); return; }
    const [t, r = "", c = ""] = it;
    const m = el(e, "mi " + c, { top: h }, `${esc(t)}<i>${r}</i>`);
    at.push({ x: x + (t.length > 24 ? w - 34 : Math.min(w - 40, 185)), y: y + h + 17, e: m, right: x + w, top: y + h });
    h += 33;
  });
  e.style.height = h + 7 + "px";
  base(e, { o: 0 });
  return { e, at };
}
const SUB = "›";
const mFile = menu(10, 66, 330, [["New Sketch", "Ctrl+N"], ["New Cloud Sketch", "Alt+Ctrl+N"], ["Open...", "Ctrl+O"], ["Open Recent", SUB], ["Sketchbook", SUB], ["Examples", SUB], ["Close", "Ctrl+W"], ["Save", "Ctrl+S"], ["Save As...", "Ctrl+Shift+S"], "-", ["Preferences...", "Ctrl+Comma"], "-", ["Advanced", SUB], "-", ["Quit", "Ctrl+Q"]]);
const toolsItems = (b, p) => [["Auto Format", "Ctrl+T"], ["Archive Sketch"], ["Manage Libraries...", "Ctrl+Shift+I"], ["Serial Monitor", "Ctrl+Shift+M"], ["Serial Plotter"], "-", ["Firmware Updater"], ["Upload SSL Root Certificates"], "-", [b, SUB], [p, SUB], ["Reload Board Data"], ["Get Board Info"], "-", ["Programmer", SUB], ["Burn Bootloader"]];
const mTools = menu(192, 66, 470, toolsItems("Board", "Port"));
const mTools2 = menu(192, 66, 470, toolsItems('Board: "FRDM-MCXA153 (mcx-arduino-core)"', "Port"));
const bi = mTools.at[9], pi = mTools2.at[10];
const mBoard = menu(662, bi.top - 7, 330, [["Boards Manager...", "Ctrl+Shift+B"], "-", ["Arduino AVR Boards", SUB], ["NXP FRDM MCX Series", SUB]]);
const mName = menu(992, mBoard.at[3].top - 7, 400, ["A153", "N947", "A156", "N236", "C444"].map((n) => [`FRDM-MCX${n} (mcx-arduino-core)`]));
const mPort = menu(662, pi.top - 7, 470, [["Serial ports", "", "head"], ["COM3 (FRDM-MCXA153 (mcx-arduino-core))"], ["COM1"]]);

// ---- the pointer and the marks
const marks = el(over, "", { position: "absolute", left: 0, top: 0 });
const ptr = el(over, "", { position: "absolute", left: 0, top: 0, width: 0, height: 0 });
const ripples = el(ptr, "", { position: "absolute" });
el(ptr, "", { position: "absolute", left: -3, top: -2 }, '<svg width="40" height="50"><path d="M3 2v33l8-7 6 14 7-3-6-14h11z" fill="#111" stroke="#fff" stroke-width="2.6" stroke-linejoin="round"/></svg>');
base(ptr, { x: 780, y: 460, o: 0 });
function click(t) {
  const r = el(ripples, "ripple");
  base(r, { s: 0.2, o: 0 });
  anim(r, { o: 1 }, t, 0); anim(r, { s: 1.35 }, t, 0.45, "out"); anim(r, { o: 0 }, t + 0.15, 0.35, "lin");
  anim(ptr, { s: 0.82 }, t - 0.06, 0.08); anim(ptr, { s: 1 }, t + 0.06, 0.14);
  sfx(t, "click");
}
const move = (p, t, d = 0.8) => anim(ptr, { x: p.x, y: p.y }, t, d);
const clickAt = (p, t, d = 0.8) => { move(p, t, d); click(t + d + 0.12); return t + d + 0.12; };
const open = (m, t) => show(m.e, t, 0.1);
const close = (m, t) => { hide(m.e, t, 0.1); m.at.forEach((a) => a && setCls(a.e, "hot", t + 0.1, false)); };
const hot = (m, i, t, on = true) => { setCls(m.at[i].e, "hot", -1, false); setCls(m.at[i].e, "hot", t, on); };
const bar = (n, t, on) => { setCls(MB[n].e, "hot", -1, false); setCls(MB[n].e, "hot", t, on); };

function camTo(x, y, s, t, d = 0.9) {
  let tx = 960 - x * s, ty = 405 - y * s;
  if (1560 * s > 1800) tx = Math.min(50, Math.max(1870 - 1560 * s, tx));
  if (860 * s > 750) ty = Math.min(30, Math.max(780 - 860 * s, ty));
  anim(cam, { x: tx, y: ty, s }, t, d);
}
const FULL = [780, 430, 0.9];
// A red frame around something in the window; `tag` puts words beside it
function mark(x, y, w, h, t0, t1, tag, side = "right", size = 30) {
  const e = el(marks, "hl", { left: x, top: y, width: w, height: h });
  base(e, { o: 0, s: 1.25 });
  anim(e, { o: 1, s: 1 }, t0, 0.35, "out"); anim(e, { s: 1.04 }, t0 + 0.5, 0.3); anim(e, { s: 1 }, t0 + 0.8, 0.3); anim(e, { o: 0 }, t1, 0.2);
  if (tag) {
    const g = el(marks, "tag", { height: size * 1.6, fontSize: size }, tag);
    const pos = { right: [x + w + 18, y + h / 2 - size * 0.8], below: [x, y + h + 16], above: [x, y - size * 1.6 - 14], corner: [0, y + h + 16] }[side];
    if (side === "left") { g.style.right = -(x - 18) + "px"; g.style.left = "auto"; g.style.top = y + h / 2 - size * 0.8 + "px"; } else if (side === "corner") { g.style.right = -(x + w) + "px"; g.style.left = "auto"; g.style.top = pos[1] + "px"; } else { g.style.left = pos[0] + "px"; g.style.top = pos[1] + "px"; }
    base(g, { o: 0 }); show(g, t0 + 0.15, 0.2); hide(g, t1, 0.2);
  }
}
