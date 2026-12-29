// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT
// A small Arduino in the browser: it reads a sketch and runs it on a simulated FRDM-MCXA153.
// It knows the part of the language and of the API that beginners' sketches use, and says so when it meets something else.
// Numbers behave as on the board (int is 32 bits, 7 / 2 is 3, a uint8_t wraps at 256); the time is simulated, in microseconds.
"use strict";

class SketchError extends Error {
  constructor(code, line, arg = "") { super(`${code} ${arg} (line ${line})`); this.code = code; this.line = line; this.arg = arg; }
}

// ---------------------------------------------------------------- the values: {t: type, v: JavaScript value}
const INTS = { int: [32, 1], long: [32, 1], int32_t: [32, 1], "unsigned int": [32, 0], "unsigned long": [32, 0], uint32_t: [32, 0], size_t: [32, 0],
  short: [16, 1], int16_t: [16, 1], uint16_t: [16, 0], word: [16, 0], "unsigned short": [16, 0], int8_t: [8, 1], uint8_t: [8, 0], byte: [8, 0],
  "unsigned char": [8, 0], char: [8, 0], bool: [1, 0], boolean: [1, 0] };
const isInt = (t) => t in INTS, isFloat = (t) => t === "float" || t === "double", isStr = (t) => t === "String" || t === "char*";
const sizeOf = (t) => (isInt(t) ? Math.max(1, INTS[t][0] / 8) : t === "double" ? 8 : 4);
const I = (v) => ({ t: "int", v: v | 0 }), U = (v) => ({ t: "unsigned long", v: v >>> 0 }), S = (v) => ({ t: "String", v }), NOTHING = { t: "void", v: 0 };
function toNumber(x) { return typeof x.v === "number" ? x.v : NaN; }
function coerce(t, x, line) {
  if (t === "auto") return x;
  if (isStr(t)) {
    if (isStr(x.t)) return { t, v: x.v };
    if (t === "String") return { t, v: x.t === "char" ? String.fromCharCode(x.v) : show(x, 10) };
    throw new SketchError("type", line, t);
  }
  if (x.t === "void" || x.t === "array" || isStr(x.t)) throw new SketchError("type", line, t);
  if (isFloat(t)) return { t, v: t === "float" ? Math.fround(x.v) : x.v };
  if (t === "bool" || t === "boolean") return { t, v: x.v ? 1 : 0 };
  const [bits, signed] = INTS[t];
  let v = isFloat(x.t) ? Math.trunc(x.v) : x.v;
  if (bits === 32) v = signed ? v | 0 : v >>> 0;
  else { v &= 2 ** bits - 1; if (signed && v >= 2 ** (bits - 1)) v -= 2 ** bits; }
  return { t, v };
}
const show = (x, how) => { // what Serial.print() sends
  if (isStr(x.t)) return x.v;
  if (x.t === "char" && how === undefined) return String.fromCharCode(x.v);
  if (isFloat(x.t)) return isNaN(x.v) ? "nan" : !isFinite(x.v) ? "inf" : x.v.toFixed(how === undefined || how === 10 ? 2 : how);
  return (how && how !== 10 ? x.v >>> 0 : x.v).toString(how || 10).toUpperCase();
};

// ---------------------------------------------------------------- reading the sketch
const PUNCT = ["<<=", ">>=", "...", "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "::",
  ..."+-*/%=<>!~&|^?:;,.(){}[]"];
const ESC = { n: "\n", t: "\t", r: "\r", 0: "\0", "\\": "\\", "'": "'", '"': '"' };

function tokenize(src, line0 = 1) {
  const out = []; let i = 0, line = line0;
  const push = (k, v, extra) => out.push({ k, v, line, ...extra });
  while (i < src.length) {
    const c = src[i];
    if (c === "\n") { line++; i++; } else if (" \t\r".includes(c)) i++; // not the wide space, which a compiler refuses
    else if (src.startsWith("//", i)) { while (i < src.length && src[i] !== "\n") i++; }
    else if (src.startsWith("/*", i)) { const e = src.indexOf("*/", i + 2); if (e < 0) throw new SketchError("comment", line); line += src.slice(i, e).split("\n").length - 1; i = e + 2; }
    else if (c === '"' || c === "'") {
      let s = "", j = i + 1;
      while (src[j] !== c) {
        if (j >= src.length || src[j] === "\n") throw new SketchError("quote", line);
        if (src[j] === "\\") { const x = src[j + 1]; if (x === "x") { const m = /^[0-9a-fA-F]{1,2}/.exec(src.slice(j + 2)); s += String.fromCharCode(parseInt(m[0], 16)); j += 2 + m[0].length; } else { s += ESC[x] ?? x; j += 2; } }
        else s += src[j++];
      }
      i = j + 1; push(c === '"' ? "str" : "chr", s);
    } else if (/[0-9]/.test(c) || (c === "." && /[0-9]/.test(src[i + 1] || ""))) {
      const m = /^(0[xX][0-9a-fA-F]+|0[bB][01]+|(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?)([uUlLfF]*)/.exec(src.slice(i));
      const s = m[1], hex = /^0[xXbB]/.test(s), float = !hex && /[.eE]/.test(s);
      push("num", hex ? Number(s) : float ? parseFloat(s) : /^0\d/.test(s) ? parseInt(s, 8) : parseInt(s, 10), { float, u: /u/i.test(m[4]), f: /f/i.test(m[4]) }); i += m[0].length;
    } else if (/[A-Za-z_]/.test(c)) { const m = /^\w+/.exec(src.slice(i)); push("id", m[0]); i += m[0].length; }
    else {
      const p = PUNCT.find((x) => src.startsWith(x, i));
      if (!p) throw new SketchError(c.charCodeAt(0) > 127 ? "wide" : "letter", line, c);
      push("p", p); i += p.length;
    }
  }
  return out;
}

function preprocess(src, defined) { // #include is dropped; #define of a value or a name, #ifdef and #if defined() work
  const macros = new Map(), keep = [], out = [];
  src.split("\n").forEach((l, n) => {
    const m = /^\s*#\s*(\w+)\s*(.*)$/.exec(l), on = keep.every((k) => k);
    if (!m) { out.push(on ? l : ""); return; }
    out.push("");
    const [, d, rest] = m, has = (name) => defined.includes(name) || macros.has(name);
    if (d === "ifdef") keep.push(has(rest.trim())); else if (d === "ifndef") keep.push(!has(rest.trim()));
    else if (d === "if") { const q = [...rest.matchAll(/(!?)\s*defined\s*\(?\s*(\w+)\s*\)?/g)]; keep.push(q.length ? q.some((x) => (x[1] ? !has(x[2]) : has(x[2]))) : !/^\s*0/.test(rest)); }
    else if (d === "else") keep.push(!keep.pop()); else if (d === "endif") keep.pop();
    else if (d === "define" && on) {
      const q = /^(\w+)(\(?)\s*(.*)$/.exec(rest);
      if (q && q[2]) throw new SketchError("macro", n + 1, q[1]);
      if (q) macros.set(q[1], tokenize(q[3], n + 1));
    }
  });
  const expand = (list, depth = 0) => list.flatMap((t) => (t.k === "id" && macros.has(t.v) && depth < 9 ? expand(macros.get(t.v).map((x) => ({ ...x, line: t.line })), depth + 1) : [t]));
  return expand(tokenize(out.join("\n")));
}

const QUAL = ["const", "volatile", "static", "inline", "constexpr"], TYPES = [...Object.keys(INTS).filter((t) => !t.includes(" ")), "void", "float", "double", "String", "auto", "unsigned", "signed"];
const PREC = { "||": 1, "&&": 2, "|": 3, "^": 4, "&": 5, "==": 6, "!=": 6, "<": 7, ">": 7, "<=": 7, ">=": 7, "<<": 8, ">>": 8, "+": 9, "-": 9, "*": 10, "/": 10, "%": 10 };
const ASSIGN = ["=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="];

function parse(tokens) {
  let p = 0;
  const end = { k: "end", v: "", line: tokens.length ? tokens[tokens.length - 1].line : 1 };
  const peek = (n = 0) => tokens[p + n] || end, is = (v, n = 0) => peek(n).v === v && peek(n).k !== "str" && peek(n).k !== "chr";
  const take = (v) => (is(v) ? tokens[p++] : null), lastLine = () => (tokens[p - 1] || end).line;
  function need(v) {
    const t = take(v);
    if (!t) throw new SketchError(v === ";" ? "semicolon" : peek().k === "end" && v === "}" ? "brace" : "expected", v === ";" ? lastLine() : peek().line, v === ";" ? "" : v);
    return t;
  }
  const atType = (n = 0) => peek(n).k === "id" && (TYPES.includes(peek(n).v) || QUAL.includes(peek(n).v));
  function type() {
    const q = []; let t = null;
    for (;;) {
      const v = peek().v;
      if (peek().k !== "id") break;
      if (QUAL.includes(v)) { q.push(v); p++; } else if (v === "unsigned" || v === "signed") { p++; const b = ["int", "long", "char", "short"].includes(peek().v) ? tokens[p++].v : "int"; if (b === "long" && is("int")) p++; t = v === "unsigned" ? "unsigned " + b : b; }
      else if (!t && TYPES.includes(v)) { t = v; p++; if ((v === "long" || v === "short") && is("int")) p++; if (v === "long" && is("long")) throw new SketchError("unsupported", peek().line, "long long"); } else break;
    }
    if (!t) throw new SketchError("expected", peek().line, "type");
    while (QUAL.includes(peek().v)) p++;
    if (is("*")) { if (t !== "char") throw new SketchError("unsupported", peek().line, t + " *"); p++; t = "char*"; while (QUAL.includes(peek().v)) p++; }
    if (is("&")) p++;
    return { t, stat: q.includes("static"), konst: q.includes("const") || q.includes("constexpr") };
  }
  function name() { const t = peek(); if (t.k !== "id") throw new SketchError("name", t.line, t.v); p++; return t.v; }
  function declare(ty) {
    const list = [];
    do {
      const line = peek().line, n = name(), d = { n, t: ty.t, line, stat: ty.stat, konst: ty.konst };
      if (take("[")) {
        d.size = is("]") ? null : expr(); need("]"); d.array = true;
        if (is("[")) throw new SketchError("unsupported", line, "[][]");
      }
      if (take("=")) d.init = is("{") ? braces() : expr(1); else if (is("{")) d.init = braces();
      else if (take("(")) { d.init = expr(1); need(")"); }
      list.push(d);
    } while (take(","));
    need(";");
    return { k: "decl", list, line: list[0].line };
  }
  function braces() { need("{"); const a = []; while (!is("}")) { a.push(expr(1)); if (!take(",")) break; } need("}"); return { k: "list", a }; }
  function block() { const line = need("{").line, body = []; while (!is("}")) { if (peek().k === "end") throw new SketchError("brace", line); body.push(stmt()); } p++; return { k: "block", body, line }; }
  function stmt() {
    const t = peek(), line = t.line;
    if (is("{")) return block();
    if (take(";")) return { k: "block", body: [], line };
    if (t.k === "id") {
      if (take("if")) { need("("); const c = expr(); need(")"); const a = stmt(); return { k: "if", c, a, b: take("else") ? stmt() : null, line }; }
      if (take("while")) { need("("); const c = expr(); need(")"); return { k: "for", c, body: stmt(), line }; }
      if (take("do")) { const body = stmt(); need("while"); need("("); const c = expr(); need(")"); need(";"); return { k: "do", c, body, line }; }
      if (take("for")) {
        need("("); let init = null;
        if (atType()) init = declare(type()); else if (!take(";")) { init = { k: "expr", e: expr(), line }; need(";"); }
        const c = is(";") ? null : expr(); need(";"); const step = is(")") ? null : expr(); need(")");
        return { k: "for", init, c, step, body: stmt(), line };
      }
      if (take("return")) { const e = is(";") ? null : expr(); need(";"); return { k: "return", e, line }; }
      if (take("break")) { need(";"); return { k: "break", line }; }
      if (take("continue")) { need(";"); return { k: "continue", line }; }
      if (take("switch")) {
        need("("); const e = expr(); need(")"); need("{"); const cases = [];
        while (!take("}")) {
          if (take("case")) { const v = expr(1); need(":"); cases.push({ v, body: [] }); } else if (take("default")) { need(":"); cases.push({ v: null, body: [] }); }
          else if (peek().k === "end" || !cases.length) throw new SketchError("brace", line); else cases[cases.length - 1].body.push(stmt());
        }
        return { k: "switch", e, cases, line };
      }
      if (["struct", "class", "enum", "typedef", "union", "template", "goto"].includes(t.v)) throw new SketchError("unsupported", line, t.v);
      if (is("void") && peek(1).k === "id" && is("(", 2)) throw new SketchError("inner", line, peek(1).v);
      if (atType() && !(is("(", 1))) return declare(type());
    }
    const e = expr(); need(";");
    return { k: "expr", e, line };
  }
  function expr(min = 0) { // 0: with commas, 1: without
    let e = assign();
    while (min === 0 && is(",")) { const line = tokens[p++].line; e = { k: "comma", a: e, b: assign(), line }; }
    return e;
  }
  function assign() {
    const a = binary(1);
    if (is("?")) { const line = tokens[p++].line, b = assign(); need(":"); return { k: "cond", c: a, a: b, b: assign(), line }; }
    if (peek().k === "p" && ASSIGN.includes(peek().v)) {
      const op = tokens[p++];
      if (a.k !== "id" && a.k !== "index") throw new SketchError("assign", op.line);
      return { k: "assign", op: op.v.slice(0, -1), a, b: assign(), line: op.line };
    }
    return a;
  }
  function binary(level) {
    let a = unary();
    while (peek().k === "p" && PREC[peek().v] >= level) { const op = tokens[p++]; a = { k: "bin", op: op.v, a, b: binary(PREC[op.v] + 1), line: op.line }; }
    return a;
  }
  function unary() {
    const t = peek();
    if (t.k === "p") {
      if (["-", "+", "!", "~"].includes(t.v)) { p++; return { k: "un", op: t.v, a: unary(), line: t.line }; }
      if (t.v === "++" || t.v === "--") { p++; return { k: "inc", d: t.v === "++" ? 1 : -1, pre: true, a: unary(), line: t.line }; }
      if (t.v === "&" || t.v === "*") throw new SketchError("unsupported", t.line, t.v);
      if (t.v === "(" && atType(1)) { p++; const ty = type(); need(")"); return { k: "cast", t: ty.t, a: unary(), line: t.line }; }
    }
    return postfix();
  }
  function args() { const a = []; need("("); while (!is(")")) { a.push(expr(1)); if (!take(",")) break; } need(")"); return a; }
  function postfix() {
    const t = peek(); let e;
    if (t.k === "num") { p++; e = { k: "const", v: t.float ? { t: t.f ? "float" : "double", v: t.v } : t.u || t.v > 0x7fffffff ? U(t.v) : I(t.v) }; }
    else if (t.k === "str") { p++; let s = t.v; while (peek().k === "str") s += tokens[p++].v; e = { k: "const", v: { t: "char*", v: s } }; }
    else if (t.k === "chr") { p++; e = { k: "const", v: { t: "char", v: t.v.charCodeAt(0) || 0 } }; }
    else if (take("(")) { e = expr(); need(")"); }
    else if (t.k === "id") {
      if (take("sizeof")) { need("("); if (atType()) e = { k: "const", v: U(sizeOf(type().t)) }; else e = { k: "sizeof", a: expr(), line: t.line }; need(")"); }
      else if (atType()) { const ty = type(); const a = args(); e = { k: "cast", t: ty.t, a: a[0], more: a[1], line: t.line }; if (!a.length) e = { k: "const", v: ty.t === "String" ? S("") : I(0) }; }
      else { p++; e = { k: "id", n: t.v, line: t.line }; }
    } else throw new SketchError(t.k === "end" ? "brace" : "expression", t.line, t.v);
    for (;;) {
      const line = peek().line;
      if (is("(")) { if (e.k !== "id") throw new SketchError("expression", line, "("); e = { k: "call", n: e.n, args: args(), line }; }
      else if (take("[")) { e = { k: "index", a: e, i: expr(), line }; need("]"); }
      else if (take(".")) { const m = name(); if (!is("(")) throw new SketchError("unsupported", line, "." + m); e = { k: "method", o: e, n: m, args: args(), line }; }
      else if (is("++") || is("--")) e = { k: "inc", d: tokens[p++].v === "++" ? 1 : -1, a: e, line };
      else return e;
    }
  }
  const globals = [], funcs = new Map();
  while (peek().k !== "end") {
    if (take(";")) continue;
    const line = peek().line;
    if (["struct", "class", "enum", "typedef", "template", "using", "namespace"].includes(peek().v)) throw new SketchError("unsupported", line, peek().v);
    if (!atType()) throw new SketchError(peek().k === "id" ? (is("(", 1) ? "outside" : "unknown") : is("}") ? "extra" : "expression", line, peek().v);
    const ty = type();
    if (peek().k === "id" && is("(", 1) && (tokens[p + 2] && (atType(2) || is(")", 2)))) {
      const n = name(), params = []; need("(");
      while (!is(")")) { const t = type(); if (t.t === "void" && is(")")) break; const q = { t: t.t, n: peek().k === "id" ? name() : "" }; if (take("[")) { need("]"); q.array = true; } params.push(q); if (!take(",")) break; }
      need(")");
      if (take(";")) continue; // a prototype
      if (funcs.has(n)) throw new SketchError("twice", line, n);
      funcs.set(n, { n, t: ty.t, params, body: block(), line });
    } else globals.push(declare(ty));
  }
  for (const n of ["setup", "loop"]) if (!funcs.has(n)) throw new SketchError("missing", end.line, n);
  return { globals, funcs };
}

// ---------------------------------------------------------------- the board
const PIN = {};
for (let i = 0; i <= 13; i++) PIN["D" + i] = i;
Object.assign(PIN, { D18: 18, D19: 19, SDA: 18, SCL: 19, A0: 14, A1: 15, A2: 16, A3: 17, A4: 20, A5: 21, SW2: 40, SW3: 41, SS: 10, MOSI: 11, MISO: 12, SCK: 13, LEDR: 5, LEDG: 6, LEDB: 3, LED_BUILTIN: 6 });
for (let i = 0; i <= 5; i++) PIN["PWM" + i] = 30 + i;
const CONSTS = { ...PIN, HIGH: 1, LOW: 0, true: 1, false: 0, INPUT: 0, OUTPUT: 1, INPUT_PULLUP: 2, INPUT_PULLDOWN: 3, CHANGE: 4, FALLING: 5, RISING: 6, DEC: 10, HEX: 16, OCT: 8, BIN: 2 };

class Board {
  constructor() { this.sw2 = this.sw3 = false; this.knob = 512; this.temp = 25; this.eeprom = new Uint8Array(1024).fill(255); this.rx = []; this.onSerial = () => {}; this.reset(); }
  reset() { // what EEPROM holds, the knob and the buttons stay, as on the board
    this.now = 0; this.pins = new Map(); this.tone = null; this.serial = false; this.irq = new Map(); this.pending = []; this.wire = { reg: 0, out: [], in: [], at: 0 }; this.lamps = {};
    this.rx = []; this.log = []; this.tones = [];
  }
  pin(n) { let p = this.pins.get(n); if (!p) this.pins.set(n, (p = { mode: 0, level: 0, duty: null, acc: 0, since: this.now })); return p; }
  height(n) { const p = this.pins.get(n); return !p || p.mode !== 1 ? null : p.duty !== null ? p.duty : p.level; } // the average level, 0 to 1; null: not driven
  settle(n) { const p = this.pin(n), h = this.height(n); p.acc += (h === null ? 0 : h) * (this.now - p.since); p.on = (p.on || 0) + (h === null ? 0 : 1 - h) * (this.now - p.since); p.since = this.now; return p; }
  average(n) { // since the last call: how bright an LED looks, for high and for low
    const p = this.settle(n), d = this.now - (p.from ?? 0), h = this.height(n), r = d > 0 ? { high: p.acc / d, low: p.on / d } : { high: h || 0, low: h === null ? 0 : 1 - h };
    p.acc = 0; p.on = 0; p.from = this.now; return r;
  }
  mode(n, m) { const p = this.settle(n); p.mode = m; if (m !== 1) p.duty = null; }
  write(n, v) { const p = this.settle(n); p.level = v ? 1 : 0; p.duty = null; if (p.mode === 1) this.log.push([this.now, n, p.level]); if (this.log.length > 4000) this.log.splice(0, 2000); }
  pwm(n, v) { const p = this.settle(n); p.mode = 1; p.duty = Math.max(0, Math.min(255, v)) / 255; }
  read(n) {
    if (n === PIN.SW2 || n === PIN.SW3) return (n === PIN.SW2 ? this.sw2 : this.sw3) ? 0 : 1; // the board has its own pull-ups
    const p = this.pin(n); return p.mode === 1 ? p.level : p.mode === 2 ? 1 : 0;
  }
  press(which, down) { // "sw2" or "sw3"
    if (this[which] === down) return;
    this[which] = down;
    const i = this.irq.get(PIN[which.toUpperCase()]);
    if (i && (i.mode === 4 || i.mode === (down ? 5 : 6))) this.pending.push(i.f);
  }
  send(s) { if (this.serial) this.onSerial(s); }
  type(s) { for (const c of s) this.rx.push(c.charCodeAt(0)); }
}

// ---------------------------------------------------------------- running it
class Runner {
  constructor(src, board) {
    this.board = board; this.ast = parse(preprocess(src, ["ARDUINO", "FRDM_MCXA153", "ARDUINO_FRDM_MCXA153", "ARDUINO_ARCH_MCX"]));
    this.seed = (Math.random() * 2 ** 31) | 0; this.gen = this.main(); this.target = 0; this.inIrq = false; this.checkNames();
  }
  run(us) { // let `us` microseconds pass
    this.target = Math.max(this.target, this.board.now) + us;
    if (!this.done) this.done = this.gen.next().done;
    if (this.done && this.board.now < this.target) this.board.now = this.target;
  }
  checkNames() { // misspelled functions and variables, before it runs: walk every body with the names in reach
    const known = (scopes, n) => n in CONSTS || scopes.some((s) => s.has(n)) || this.ast.funcs.has(n), self = this;
    const g = new Set();
    function walk(x, sc) {
      if (!x || typeof x !== "object") return;
      if (Array.isArray(x)) { x.forEach((y) => walk(y, sc)); return; }
      if (x.k === "block") { const s = [...sc, new Set()]; x.body.forEach((y) => walk(y, s)); return; }
      if (x.k === "for") { const s = [...sc, new Set()]; [x.init, x.c, x.step, x.body].forEach((y) => walk(y, s)); return; }
      if (x.k === "decl") { x.list.forEach((d) => { walk(d.size, sc); walk(d.init, sc); if (sc[sc.length - 1].has(d.n)) throw new SketchError("twice", d.line, d.n); sc[sc.length - 1].add(d.n); }); return; }
      if (x.k === "id" && !known(sc, x.n)) throw new SketchError("unknown", x.line, x.n);
      if (x.k === "call" && !self.ast.funcs.has(x.n) && !(x.n in API)) throw new SketchError("unknown", x.line, x.n);
      if (x.k === "method") {
        if (x.o.k === "id" && x.o.n in OBJECTS && !sc.some((s) => s.has(x.o.n))) { if (!(x.n in OBJECTS[x.o.n])) throw new SketchError("unknown", x.line, x.o.n + "." + x.n); } else { walk(x.o, sc); if (!(x.n in STRING)) throw new SketchError("unknown", x.line, "." + x.n); }
        walk(x.args, sc); return;
      }
      for (const k in x) if (k !== "v" || Array.isArray(x[k]) || (x[k] && x[k].k)) walk(x[k], sc);
    }
    this.ast.globals.forEach((d) => walk(d, [g]));
    for (const f of this.ast.funcs.values()) walk(f.body, [g, new Set(f.params.map((q) => q.n))]);
  }
  *main() {
    this.globals = new Map();
    for (const d of this.ast.globals) yield* this.declare(d, [this.globals]);
    yield* this.call(this.ast.funcs.get("setup"), []);
    const loop = this.ast.funcs.get("loop");
    for (;;) yield* this.call(loop, []);
  }
  *spend(us) { // time passes; the interrupts that came in run, and the screen is drawn when the time given is used up
    const b = this.board, end = b.now + us;
    for (;;) {
      if (b.tone && b.tone.until <= Math.min(end, this.target)) b.tone = null;
      b.now = Math.min(end, Math.max(b.now, this.target));
      if (b.pending.length && !this.inIrq) { this.inIrq = true; const f = b.pending.shift(); yield* this.call(f, []); this.inIrq = false; continue; }
      if (b.now >= end) return;
      yield;
    }
  }
  *call(f, vals) {
    if ((this.depth = (this.depth || 0) + 1) > 200) throw new SketchError("deep", f.line, f.n);
    const scope = new Map();
    f.params.forEach((q, i) => scope.set(q.n, { v: q.array ? vals[i] : coerce(q.t, vals[i] || I(0), f.line), t: q.array ? "array" : q.t }));
    const r = yield* this.stmt(f.body, [this.globals, scope]);
    yield* this.spend(1); this.depth--;
    return r && r.k === "return" && r.v ? (f.t === "void" ? NOTHING : coerce(f.t, r.v, f.line)) : NOTHING;
  }
  *declare(s, sc) {
    for (const d of s.list) {
      const scope = sc[sc.length - 1];
      if (d.stat && sc.length > 1) { if (d.kept) { scope.set(d.n, d.kept); continue; } }
      let v;
      if (d.array) {
        const init = d.init && d.init.k === "list" ? d.init.a : [], a = [];
        if (d.init && d.init.k !== "list") { const x = yield* this.ev(d.init, sc); v = { t: "array", of: "char", v: [...x.v].map((c) => ({ t: "char", v: c.charCodeAt(0) })) }; }
        else {
          for (const e of init) a.push(coerce(d.t, yield* this.ev(e, sc), d.line));
          const n = d.size ? toNumber(yield* this.ev(d.size, sc)) : a.length;
          if (!(n >= 0 && n <= 20000)) throw new SketchError("size", d.line, d.n);
          while (a.length < n) a.push(isStr(d.t) ? { t: d.t, v: "" } : { t: d.t, v: 0 });
          v = { t: "array", of: d.t, v: a };
        }
      } else v = d.init ? coerce(d.t, d.init.k === "list" ? (d.init.a.length ? yield* this.ev(d.init.a[0], sc) : I(0)) : yield* this.ev(d.init, sc), d.line) : isStr(d.t) ? { t: d.t, v: "" } : { t: d.t, v: 0 };
      const cell = { v, t: d.array ? "array" : d.t === "auto" ? v.t : d.t, konst: d.konst };
      scope.set(d.n, cell);
      if (d.stat && sc.length > 1) { d.kept = cell; }
    }
  }
  *stmt(s, sc) {
    this.line = s.line;
    if (s.k !== "block") yield* this.spend(3);
    switch (s.k) {
      case "block": { const inner = [...sc, new Map()]; for (const x of s.body) { const r = yield* this.stmt(x, inner); if (r) return r; } return; }
      case "decl": yield* this.declare(s, sc); return;
      case "expr": yield* this.ev(s.e, sc); return;
      case "if": if (truth(yield* this.ev(s.c, sc), s.line)) return yield* this.stmt(s.a, sc); if (s.b) return yield* this.stmt(s.b, sc); return;
      case "for": {
        const inner = [...sc, new Map()];
        if (s.init) yield* this.stmt(s.init, inner);
        while (!s.c || truth(yield* this.ev(s.c, inner), s.line)) {
          const r = yield* this.stmt(s.body, inner);
          if (r && r.k === "break") break; if (r && r.k === "return") return r;
          if (s.step) yield* this.ev(s.step, inner);
          yield* this.spend(1);
        }
        return;
      }
      case "do": do { const r = yield* this.stmt(s.body, sc); if (r && r.k === "break") break; if (r && r.k === "return") return r; yield* this.spend(1); } while (truth(yield* this.ev(s.c, sc), s.line)); return;
      case "switch": {
        const v = yield* this.ev(s.e, sc); let on = false;
        for (let pass = 0; pass < 2 && !on; pass++) for (const c of s.cases) {
          if (!on) on = pass ? !c.v : c.v && (yield* this.ev(c.v, sc)).v === v.v;
          if (on) for (const x of c.body) { const r = yield* this.stmt(x, sc); if (r) { if (r.k === "break") return; return r; } }
        }
        return;
      }
      case "return": return { k: "return", v: s.e ? yield* this.ev(s.e, sc) : null };
      case "break": case "continue": return { k: s.k };
    }
  }
  find(n, sc, line) { for (let i = sc.length - 1; i >= 0; i--) { const c = sc[i].get(n); if (c) return c; } throw new SketchError("unknown", line, n); }
  *place(e, sc) { // something that can be written to
    if (e.k === "id") { const c = this.find(e.n, sc, e.line); if (c.konst) throw new SketchError("constant", e.line, e.n); return c; }
    if (e.k !== "index") throw new SketchError("assign", this.line);
    const a = yield* this.ev(e.a, sc), i = toNumber(yield* this.ev(e.i, sc));
    if (a.t !== "array") throw new SketchError("type", e.line, "[]");
    if (!(i >= 0 && i < a.v.length)) throw new SketchError("range", e.line, i);
    return { get v() { return a.v[i]; }, set v(x) { a.v[i] = x; }, t: a.of };
  }
  *ev(e, sc) {
    switch (e.k) {
      case "const": return e.v;
      case "id": {
        for (let i = sc.length - 1; i >= 0; i--) { const c = sc[i].get(e.n); if (c) return c.v; }
        if (e.n in CONSTS) return I(CONSTS[e.n]);
        if (this.ast.funcs.has(e.n)) return { t: "function", v: this.ast.funcs.get(e.n) };
        throw new SketchError("unknown", e.line, e.n);
      }
      case "comma": yield* this.ev(e.a, sc); return yield* this.ev(e.b, sc);
      case "cond": return truth(yield* this.ev(e.c, sc), e.line) ? yield* this.ev(e.a, sc) : yield* this.ev(e.b, sc);
      case "cast": { const v = yield* this.ev(e.a, sc); if (e.more) return S(show(v, toNumber(yield* this.ev(e.more, sc)))); return coerce(e.t, v, e.line); }
      case "sizeof": { const v = yield* this.ev(e.a, sc); return U(v.t === "array" ? v.v.length * sizeOf(v.of) : sizeOf(v.t)); }
      case "un": {
        const v = yield* this.ev(e.a, sc);
        if (e.op === "!") return { t: "bool", v: truth(v, e.line) ? 0 : 1 };
        if (!isInt(v.t) && !isFloat(v.t)) throw new SketchError("type", e.line, e.op);
        if (e.op === "~") return v.t.startsWith("unsigned") || v.t === "uint32_t" ? U(~v.v) : I(~v.v);
        return e.op === "-" ? (isFloat(v.t) ? { t: v.t, v: -v.v } : promote(v).t === "int" ? I(-v.v) : U(-v.v)) : v;
      }
      case "inc": { const c = yield* this.place(e.a, sc), old = c.v; c.v = coerce(c.t, arith("+", old, I(e.d), e.line), e.line); return e.pre ? c.v : old; }
      case "assign": { const c = yield* this.place(e.a, sc), b = yield* this.ev(e.b, sc); c.v = c.t === "array" ? b : coerce(c.t, e.op ? arith(e.op, c.v, b, e.line) : b, e.line); return c.v; }
      case "bin": {
        const a = yield* this.ev(e.a, sc);
        if (e.op === "&&") return { t: "bool", v: truth(a, e.line) && truth(yield* this.ev(e.b, sc), e.line) ? 1 : 0 };
        if (e.op === "||") return { t: "bool", v: truth(a, e.line) || truth(yield* this.ev(e.b, sc), e.line) ? 1 : 0 };
        return arith(e.op, a, yield* this.ev(e.b, sc), e.line);
      }
      case "index": {
        const a = yield* this.ev(e.a, sc), i = toNumber(yield* this.ev(e.i, sc));
        if (isStr(a.t)) return { t: "char", v: a.v.charCodeAt(i) || 0 };
        if (a.t !== "array") throw new SketchError("type", e.line, "[]");
        if (!(i >= 0 && i < a.v.length)) throw new SketchError("range", e.line, i);
        return a.v[i];
      }
      case "call": {
        const f = this.ast.funcs.get(e.n), v = [];
        for (const a of e.args) v.push(yield* this.ev(a, sc));
        if (f) { if (v.length !== f.params.length) throw new SketchError("count", e.line, e.n); return yield* this.call(f, v); }
        const [min, fn] = API[e.n]; if (v.length < min) throw new SketchError("count", e.line, e.n);
        const r = fn(this, v, e); return r && r.next ? yield* r : r || NOTHING;
      }
      case "method": {
        const known = e.o.k === "id" && e.o.n in OBJECTS && !sc.some((s) => s.has(e.o.n)), v = [];
        if (known && e.o.n === "EEPROM" && (e.n === "get" || e.n === "put")) { const at = toNumber(yield* this.ev(e.args[0], sc)); return this.eepromCell(e, at, e.n === "get" ? yield* this.place(e.args[1], sc) : { v: yield* this.ev(e.args[1], sc) }); }
        for (const a of e.args) v.push(yield* this.ev(a, sc));
        if (known) { const r = OBJECTS[e.o.n][e.n](this, v, e); return r && r.next ? yield* r : r || NOTHING; }
        const s = yield* this.ev(e.o, sc);
        if (!isStr(s.t)) throw new SketchError("type", e.line, "." + e.n);
        const r = STRING[e.n](s.v, v);
        if (r.change !== undefined) { (yield* this.place(e.o, sc)).v = S(r.change); return NOTHING; }
        return r;
      }
    }
    throw new SketchError("unsupported", this.line, e.k);
  }
  eepromCell(e, at, cell) {
    const x = e.n === "get" ? { t: cell.t, v: 0 } : cell.v, n = sizeOf(x.t), d = new DataView(this.board.eeprom.buffer);
    if (!isInt(x.t) && !isFloat(x.t)) throw new SketchError("unsupported", e.line, "EEPROM." + e.n + "(" + x.t + ")");
    if (!(at >= 0 && at + n <= 1024)) throw new SketchError("range", e.line, at);
    const kind = isFloat(x.t) ? "Float" + n * 8 : (INTS[x.t][1] ? "Int" : "Uint") + n * 8;
    if (e.n === "put") { d["set" + kind](at, x.v, true); return x; }
    cell.v = coerce(cell.t, { t: isFloat(x.t) ? "double" : "unsigned long", v: d["get" + kind](at, true) }, e.line);
    return cell.v;
  }
  random() { this.seed = (Math.imul(this.seed, 1103515245) + 12345) & 0x7fffffff; return this.seed / 0x7fffffff; }
}
const promote = (x) => (isFloat(x.t) ? x : INTS[x.t][0] === 32 && !INTS[x.t][1] ? { t: "unsigned long", v: x.v } : { t: "int", v: x.v });
function truth(x, line) { if (typeof x.v !== "number") throw new SketchError("type", line, "if"); return x.v !== 0; }
function arith(op, a, b, line) {
  if (isStr(a.t) || isStr(b.t)) {
    if (op === "+" && (a.t === "String" || b.t === "String")) return S(show(a) + show(b));
    const c = { "==": (x, y) => x === y, "!=": (x, y) => x !== y, "<": (x, y) => x < y, ">": (x, y) => x > y }[op];
    if (c && isStr(a.t) && isStr(b.t) && (a.t === "String" || b.t === "String")) return { t: "bool", v: c(a.v, b.v) ? 1 : 0 };
    throw new SketchError("text", line, op);
  }
  if (typeof a.v !== "number" || typeof b.v !== "number") throw new SketchError("type", line, op);
  const x = promote(a), y = promote(b), f = isFloat(x.t) || isFloat(y.t), u = !f && (x.t !== "int" || y.t !== "int");
  const p = u ? x.v >>> 0 : x.v, q = u ? y.v >>> 0 : y.v, B = (v) => ({ t: "bool", v: v ? 1 : 0 });
  const N = (v) => (f ? { t: x.t === "double" || y.t === "double" ? "double" : "float", v } : u ? U(v) : I(v));
  switch (op) {
    case "==": return B(p === q); case "!=": return B(p !== q); case "<": return B(p < q); case ">": return B(p > q); case "<=": return B(p <= q); case ">=": return B(p >= q);
    case "+": return N(p + q); case "-": return N(p - q); case "*": return f ? N(p * q) : N(Math.imul(p, q));
    case "/": if (f) return N(p / q); if (q === 0) throw new SketchError("zero", line); return N(Math.trunc(p / q));
    case "%": if (f) throw new SketchError("type", line, "%"); if (q === 0) throw new SketchError("zero", line); return N(p % q);
  }
  if (f) throw new SketchError("type", line, op);
  switch (op) { case "&": return N(p & q); case "|": return N(p | q); case "^": return N(p ^ q); case "<<": return x.t === "int" ? I(p << q) : U(p << q); case ">>": return x.t === "int" ? I(p >> q) : U(p >>> q); }
}

// ---------------------------------------------------------------- the functions of the Arduino API: [least arguments, function]
const n = (v, i) => toNumber(v[i]), D = (v) => ({ t: "double", v }), pick = (f) => (r, v) => (f(n(v, 0), n(v, 1)) ? v[0] : v[1]);
const API = {
  pinMode: [2, (r, v) => r.board.mode(n(v, 0), n(v, 1))], digitalWrite: [2, (r, v) => r.board.write(n(v, 0), n(v, 1))], digitalRead: [1, (r, v) => I(r.board.read(n(v, 0)))],
  analogRead: [1, (r, v) => I([0, 14].includes(n(v, 0)) ? Math.max(0, Math.min(1023, r.board.knob)) : 300 + Math.floor(Math.random() * 40))], analogWrite: [2, (r, v) => r.board.pwm(n(v, 0), n(v, 1))],
  delay: [1, (r, v) => r.spend(Math.max(0, n(v, 0)) * 1000)], delayMicroseconds: [1, (r, v) => r.spend(Math.max(0, n(v, 0)))],
  millis: [0, (r) => U(r.board.now / 1000)], micros: [0, (r) => U(r.board.now)],
  tone: [2, (r, v) => { r.board.tone = { pin: n(v, 0), f: n(v, 1), until: v[2] && n(v, 2) > 0 ? r.board.now + n(v, 2) * 1000 : Infinity }; r.board.tones.push(n(v, 1)); if (r.board.tones.length > 500) r.board.tones.shift(); }], noTone: [1, (r) => { r.board.tone = null; }],
  attachInterrupt: [3, (r, v, e) => { if (v[1].t !== "function") throw new SketchError("type", e.line, "attachInterrupt"); r.board.irq.set(n(v, 0), { f: v[1].v, mode: n(v, 2) }); }], detachInterrupt: [1, (r, v) => { r.board.irq.delete(n(v, 0)); }], digitalPinToInterrupt: [1, (r, v) => v[0]], interrupts: [0, () => NOTHING], noInterrupts: [0, () => NOTHING],
  min: [2, pick((a, b) => a < b)], max: [2, pick((a, b) => a > b)], abs: [1, (r, v) => (isFloat(v[0].t) ? D(Math.abs(v[0].v)) : I(Math.abs(v[0].v)))], constrain: [3, (r, v) => (n(v, 0) < n(v, 1) ? v[1] : n(v, 0) > n(v, 2) ? v[2] : v[0])],
  map: [5, (r, v, e) => { const [x, a, b, c, d] = v.map((q) => Math.trunc(q.v)); if (a === b) throw new SketchError("zero", e.line); return I(Math.trunc(((x - a) * (d - c)) / (b - a)) + c); }],
  random: [1, (r, v) => { const a = v[1] ? n(v, 0) : 0, b = v[1] ? n(v, 1) : n(v, 0); return I(b > a ? a + Math.floor(r.random() * (b - a)) % (b - a) : a); }], randomSeed: [1, (r, v) => { r.seed = n(v, 0) | 1; }],
  sq: [1, (r, v) => arith("*", v[0], v[0])], pow: [2, (r, v) => D(Math.pow(n(v, 0), n(v, 1)))], sqrt: [1, (r, v) => D(Math.sqrt(n(v, 0)))], round: [1, (r, v) => I(Math.round(n(v, 0)))], sin: [1, (r, v) => D(Math.sin(n(v, 0)))], cos: [1, (r, v) => D(Math.cos(n(v, 0)))], F: [1, (r, v) => v[0]],
};
const line = (f) => (r, v, e) => { const s = v.length ? show(v[0].t === "array" ? { t: "char*", v: v[0].v.map((c) => String.fromCharCode(c.v)).join("") } : v[0], v[1] ? n(v, 1) : undefined) : ""; if (v[0] && (v[0].t === "void" || v[0].t === "function")) throw new SketchError("type", e.line, "print"); r.board.send(s + f); return r.spend(4 * (s.length + f.length)); };
const SERIAL = {
  begin: (r) => { r.board.serial = true; }, end: (r) => { r.board.serial = false; }, print: line(""), println: line("\r\n"), write: (r, v) => { r.board.send(isStr(v[0].t) ? v[0].v : String.fromCharCode(n(v, 0) & 255)); }, flush: () => NOTHING,
  available: (r) => I(r.board.rx.length), read: (r) => I(r.board.rx.length ? r.board.rx.shift() : -1), peek: (r) => I(r.board.rx.length ? r.board.rx[0] : -1), setTimeout: () => NOTHING,
  parseInt: function* (r) { // waits up to a second for each character, as the real one does
    const next = function* () { const end = r.board.now + 1e6; while (!r.board.rx.length && r.board.now < end) yield* r.spend(1000); return r.board.rx.length ? r.board.rx[0] : -1; };
    let c, s = "";
    for (;;) { c = yield* next(); if (c < 0) return I(0); if ((c >= 48 && c <= 57) || c === 45) break; r.board.rx.shift(); }
    while (c >= 0 && ((c >= 48 && c <= 57) || (c === 45 && !s))) { s += String.fromCharCode(r.board.rx.shift()); c = yield* next(); }
    return I(parseInt(s, 10) || 0);
  },
  readStringUntil: function* (r, v) { let s = "", t = r.board.now; const stop = n(v, 0); while (r.board.now - t < 1e6) { if (!r.board.rx.length) { yield* r.spend(1000); continue; } const c = r.board.rx.shift(); t = r.board.now; if (c === stop) break; s += String.fromCharCode(c); } return S(s); },
  readString: function* (r) { let s = "", t = r.board.now; while (r.board.now - t < 1e6) { if (!r.board.rx.length) { yield* r.spend(1000); continue; } s += String.fromCharCode(r.board.rx.shift()); t = r.board.now; } return S(s); },
};
const wire = (sensor) => ({ // the P3T1755 temperature sensor, on Wire1 as on the board; nothing is on Wire
  begin: () => NOTHING, setClock: () => NOTHING, beginTransmission: (r, v) => { r.board.wire.at = n(v, 0); r.board.wire.out = []; }, write: (r, v) => { r.board.wire.out.push(n(v, 0)); return I(1); },
  endTransmission: (r) => { const w = r.board.wire, ok = sensor && w.at === 0x48; if (ok && w.out.length) w.reg = w.out[0]; return I(ok ? 0 : 2); },
  requestFrom: (r, v) => { const w = r.board.wire, ok = sensor && n(v, 0) === 0x48; const raw = (Math.round(r.board.temp / 0.0625) << 4) & 0xffff; w.in = ok ? (w.reg === 0 ? [raw >> 8, raw & 255] : [0, 0]).slice(0, n(v, 1)) : []; return I(w.in.length); },
  available: (r) => I(r.board.wire.in.length), read: (r) => I(r.board.wire.in.length ? r.board.wire.in.shift() : -1),
});
const cellAt = (r, v, e) => { const a = n(v, 0); if (!(a >= 0 && a < 1024)) throw new SketchError("range", e.line, a); return a; };
const OBJECTS = { Serial: SERIAL, Wire: wire(false), Wire1: wire(true), EEPROM: { read: (r, v, e) => I(r.board.eeprom[cellAt(r, v, e)]), write: (r, v, e) => { r.board.eeprom[cellAt(r, v, e)] = n(v, 1); }, update: (r, v, e) => { r.board.eeprom[cellAt(r, v, e)] = n(v, 1); }, length: () => I(1024), get: 1, put: 1 } };
const B = (v) => ({ t: "bool", v: v ? 1 : 0 });
const STRING = {
  length: (s) => I(s.length), toInt: (s) => I(parseInt(s, 10) || 0), toFloat: (s) => ({ t: "float", v: parseFloat(s) || 0 }), charAt: (s, v) => ({ t: "char", v: s.charCodeAt(n(v, 0)) || 0 }), c_str: (s) => ({ t: "char*", v: s }),
  substring: (s, v) => S(s.substring(n(v, 0), v[1] ? n(v, 1) : undefined)), indexOf: (s, v) => I(s.indexOf(show(v[0]))), equals: (s, v) => B(s === v[0].v), startsWith: (s, v) => B(s.startsWith(v[0].v)), endsWith: (s, v) => B(s.endsWith(v[0].v)),
  toUpperCase: (s) => ({ change: s.toUpperCase() }), toLowerCase: (s) => ({ change: s.toLowerCase() }), trim: (s) => ({ change: s.trim() }), replace: (s, v) => ({ change: s.split(show(v[0])).join(show(v[1])) }),
};
// The known name closest to a misspelled one, or null
function nearest(word) {
  const [obj, member] = word.includes(".") ? word.split(".") : [null, word];
  const pool = obj === null ? [...Object.keys(API), ...Object.keys(CONSTS), ...Object.keys(OBJECTS), ...TYPES, "if", "else", "while", "for", "return"] : Object.keys(OBJECTS[obj] || STRING);
  const dist = (a, b) => { let row = [...Array(b.length + 1).keys()]; for (let i = 1; i <= a.length; i++) { let prev = row[0]; row[0] = i; for (let j = 1; j <= b.length; j++) { const t = row[j]; row[j] = Math.min(row[j] + 1, row[j - 1] + 1, prev + (a[i - 1] === b[j - 1] ? 0 : 1)); prev = t; } } return row[b.length]; };
  let best = null, score = Math.max(1, Math.floor(member.length / 4)) + 0.5;
  for (const w of pool) { const d = w.toLowerCase() === member.toLowerCase() ? 0.1 : dist(w, member); if (d < score || (d === score && w.length > best.length)) { score = d; best = w; } }
  return best && (obj ? obj + "." + best : best);
}
