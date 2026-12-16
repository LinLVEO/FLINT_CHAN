"use strict";
// f162_reach.js -- f162 的机制：照身面。一行源码一处破坏，看塔的哪一位灭。
const fs = require("fs");
const path = require("path");
const os = require("os");
const { spawnSync } = require("child_process");

const LAB = path.join(__dirname, "..", "..");
const HLC = path.join(LAB, "hlc.exe");
const LIBREL = "lib/fmt_lib.fl";
const TOWERNAME = "f162_fmt_reach.fl";
const TOWER = path.join(__dirname, TOWERNAME);

const FP_SRC = `include "../../lib/fmt_lib.fl"

int fx(char *o, int n) {
  char *hd = "0123456789abcdef";
  char t[16];
  int i = 0;
  int j = 0;
  int_64 v = n;
  if (n < 0) { v = v + 4294967296; }
  if (v == 0) { t[0] = '0'; i = 1; }
  while (v != 0) { t[i] = hd[v & 15]; v = v >> 4; i = i + 1; }
  while (i > 0) { i = i - 1; o[j] = t[i]; j = j + 1; }
  o[j] = 0;
  return j;
}

int fz(char *b, int n) {
  int i = 0;
  while (i < n) { b[i] = 46; i = i + 1; }
  return 0;
}

int fshow(char *tag, char *s, int n) {
  char h[1024];
  char *hd = "0123456789abcdef";
  int i = 0;
  int j = 0;
  while (i < n) {
    h[j] = hd[(s[i] >> 4) & 15]; j = j + 1;
    h[j] = hd[s[i] & 15]; j = j + 1;
    i = i + 1;
  }
  h[j] = 0;
  print([tag, "=", h, ":", n, "\\n"]);
  return 0;
}

int main() {
  char b[256];
  int p = 0;
  fz(b, 256);
  p = std::fmt_str(b, 0, "abc");
  fshow("D_STR", b, p);
  fz(b, 256);
  p = std::fmt_str(b, 4, "hello");
  fshow("D_STR2", b, p);
  fz(b, 256);
  p = std::fmt_int(b, 0, 0);
  fshow("D_INT0", b, p);
  fz(b, 256);
  p = std::fmt_int(b, 0, 123456789);
  fshow("D_INTPOS", b, p);
  fz(b, 256);
  p = std::fmt_int(b, 0, -98765);
  fshow("D_INTNEG", b, p);
  fz(b, 256);
  p = std::fmt_int(b, 0, 2147483647);
  fshow("D_INTMAX", b, p);
  fz(b, 256);
  p = std::fmt_int(b, 0, -2147483647 - 1);
  fshow("D_INTMIN", b, p);
  fz(b, 256);
  p = std::fmt_hex(b, 0, 0);
  fshow("D_HEX0", b, p);
  fz(b, 256);
  p = std::fmt_hex(b, 0, 0xabcdef01);
  fshow("D_HEXPOS", b, p);
  fz(b, 256);
  p = std::fmt_hex(b, 0, -1);
  fshow("D_HEXNEG", b, p);
  fz(b, 256);
  p = std::fmt_hex(b, 0, -2147483647 - 1);
  fshow("D_HEXMIN", b, p);
  fz(b, 256);
  p = std::fmt_char(b, 5, 'A');
  fshow("D_CHAR", b, p);
  fz(b, 256);
  p = std::fmt_end(b, 6);
  fshow("D_END", b, p);
  fz(b, 256);
  p = std::fmt_str(b, 0, "x=");
  p = std::fmt_int(b, p, -7);
  p = std::fmt_char(b, p, '|');
  p = std::fmt_hex(b, p, 255);
  p = std::fmt_end(b, p);
  fshow("D_CHAIN", b, p);
  return 0;
}
`;

const MUTANTS = [
  { id: "M01", line: 11, from: "  return pos + i;", to: "  return pos;" },
  { id: "M02", line: 11, from: "  return pos + i;", to: "  return i + pos;" },
  { id: "M03", line: 10, from: "buf[pos + i] = s[i]", to: "buf[pos] = s[i]" },
  { id: "M04", line: 22, from: "    tmp[i] = '0' + n % 10;", to: "    tmp[i] = '1' + n % 10;" },
  { id: "M05", line: 23, from: "    n = n / 10;", to: "    n = n >> 3;" },
  { id: "M06", line: 20, from: "  if (n == 0) { tmp[0] = '0'; i = 1; }", to: "  if (n == 0) { i = 0; }" },
  { id: "M07", line: 27, from: "  if (neg != 0) { buf[j] = '-'; j = j + 1; }", to: "  if (neg != 0) { j = j + 1; }" },
  { id: "M08", line: 41, from: "digits[10] = 'a'; digits[11] = 'b'", to: "digits[10] = 'A'; digits[11] = 'B'" },
  { id: "M09", line: 49, from: "    v = v >> 4;", to: "    v = v / 16;" },
  { id: "M10", line: 47, from: "  while (v != 0 && i < 8) {", to: "  while (v != 0 && i < 7) {" },
  { id: "M11", line: 46, from: "  if (v == 0) { tmp[0] = '0'; i = 1; }", to: "  if (v == 0) { i = 0; }" },
  { id: "M12", line: 48, from: "    tmp[i] = digits[v & 15];", to: "    tmp[i] = digits[v & 7];" },
  { id: "M13", line: 63, from: "  buf[pos] = c;", to: "  buf[pos + 1] = c;" },
  { id: "M14", line: 64, from: "  return pos + 1;", to: "  return pos;" },
  { id: "M15", line: 69, from: "  buf[pos] = 0;", to: "  buf[pos] = 1;" },
  { id: "M16", line: 70, from: "  return pos;", to: "  return pos + 1;" },
  { id: "M17", line: 16, from: "  char tmp[12];", to: "  char tmp[10];" },
  { id: "M18", line: 43, from: "  char tmp[8];", to: "  char tmp[16];" },
  { id: "M19", line: 19, from:
"  int neg = 0;\n  if (n < 0) { neg = 1; n = -n; }\n  if (n == 0) { tmp[0] = '0'; i = 1; }\n  while (n != 0) {\n    tmp[i] = '0' + n % 10;\n    n = n / 10;\n    i = i + 1;\n  }",
    to:
"  int neg = 0;\n  int_64 w = n;\n  if (w < 0) { neg = 1; w = 0 - w; }\n  if (w == 0) { tmp[0] = '0'; i = 1; }\n  while (w != 0) {\n    tmp[i] = (char)('0' + w % 10);\n    w = w / 10;\n    i = i + 1;\n  }" },
  { id: "M20", line: 21, from: "  while (n != 0) {", to: "  while (n > 9) {" },
  { id: "M21", line: 19, from: "  if (n < 0) { neg = 1; n = -n; }", to: "  if (n < 0) { neg = 1; n = n; }" },
  { id: "M22", line: 19, from: "  if (n < 0) { neg = 1; n = -n; }", to: "  if (n < 0) { neg = 1; n = 0 - n; }" },
  { id: "M23", line: 20, from: "  if (n == 0) { tmp[0] = '0'; i = 1; }", to: "  if (n == 0) { tmp[0] = '0'; tmp[1] = '0'; i = 2; }" },
];

const BITS = 8;
const FULL = 255;

function run(exe, args, opts) {
  const r = spawnSync(exe, args || [], Object.assign({ encoding: "utf8", timeout: 20000, windowsHide: true }, opts || {}));
  return { status: r.status, out: (r.stdout || ""), err: (r.stderr || "") };
}

function mirror(dir, libText, withFp) {
  fs.mkdirSync(path.join(dir, "test", "facts"), { recursive: true });
  fs.mkdirSync(path.join(dir, "lib"), { recursive: true });
  fs.copyFileSync(TOWER, path.join(dir, "test", "facts", TOWERNAME));
  fs.writeFileSync(path.join(dir, LIBREL), libText, "utf8");
  if (withFp) fs.writeFileSync(path.join(dir, "test", "facts", "fp.fl"), FP_SRC, "utf8");
}

function compileRun(dir, srcRel, exeName) {
  const src = path.join(dir, srcRel);
  const exe = path.join(dir, exeName);
  const c = run(HLC, ["-o", exe, src]);
  if (c.status !== 0 || !fs.existsSync(exe)) return { ok: false, why: (c.err + c.out).trim().slice(0, 300) };
  const r = run(exe);
  return { ok: true, status: r.status, out: r.out };
}

function towerMask(dir) {
  const t = compileRun(dir, path.join("test", "facts", TOWERNAME), "tower.exe");
  if (!t.ok) return { ok: false, why: t.why };
  const m = /mask=(\d+)/.exec(t.out);
  if (!m) return { ok: false, why: "no mask line: " + t.out.trim() };
  return { ok: true, mask: parseInt(m[1], 10), exit: t.status };
}

function fpLines(dir) {
  const t = compileRun(dir, path.join("test", "facts", "fp.fl"), "fp.exe");
  if (!t.ok) return { ok: false, why: t.why };
  const map = {};
  for (const ln of t.out.split(/\r?\n/)) {
    const m = /^(D_[A-Z0-9]+)=(.*)$/.exec(ln.trim());
    if (m) map[m[1]] = m[2];
  }
  return { ok: true, map };
}

function bitsOf(mask) {
  const dead = [];
  for (let i = 0; i < BITS; i++) if ((mask & (1 << i)) === 0) dead.push(i);
  return dead;
}

function bitset(mask) {
  let s = "";
  for (let i = 0; i < BITS; i++) s += ((mask & (1 << i)) !== 0 ? "1" : "0");
  return s;
}

function main() {
  const args = process.argv.slice(2);
  const verify = args.includes("--verify");
  const root = path.join(os.tmpdir(), "f162-reach");
  fs.rmSync(root, { recursive: true, force: true });
  const libText = fs.readFileSync(path.join(LAB, LIBREL), "utf8");

  let bad = 0;
  const say = (s) => console.log(s);

  say("F162 REACH");

  const baseDir = path.join(root, "base");
  mirror(baseDir, libText, true);
  const base = towerMask(baseDir);
  if (!base.ok) { say("BASE FAIL " + base.why); process.exit(2); }
  const baseFp = fpLines(baseDir);
  if (!baseFp.ok) { say("BASE FP FAIL " + baseFp.why); process.exit(2); }
  say(`BASE mask=${base.mask} exit=${base.exit} bits=${bitset(base.mask)} fps=${Object.keys(baseFp.map).length}`);

  for (const mu of MUTANTS) {
    const n = libText.split(mu.from).length - 1;
    if (n !== 1) {
      say(`MUTANT-BAD ${mu.id} from 命中 ${n} 次（必须 1）`);
      bad = 1;
    }
  }

  const rows = [];
  const killBy = {};
  for (let i = 0; i < BITS; i++) killBy["b" + i] = [];
  const darkDomains = {};

  for (const mu of MUTANTS) {
    const dir = path.join(root, mu.id);
    const mutLib = libText.split(mu.from).join(mu.to);
    mirror(dir, mutLib, true);
    const t = towerMask(dir);
    const f = fpLines(dir);
    if (!t.ok) { say(`MUT ${mu.id} lib/fmt_lib.fl:${mu.line} COMPILE-OR-RUN-FAIL ${t.why}`); bad = 1; continue; }
    const dead = bitsOf(t.mask);
    for (const d of dead) killBy["b" + d].push(mu.id);
    let fpDiff = [];
    if (!f.ok) { say(`MUT ${mu.id} FP FAIL ${f.why}`); bad = 1; }
    else {
      for (const k of Object.keys(baseFp.map)) {
        if (baseFp.map[k] !== f.map[k]) fpDiff.push(k);
      }
    }
    const status = dead.length === 0 ? (fpDiff.length === 0 ? "SURVIVED-EQ" : "SURVIVED-DARK") : "KILLED";
    if (status === "SURVIVED-DARK") for (const d of fpDiff) darkDomains[d] = (darkDomains[d] || 0) + 1;
    rows.push({ mu, mask: t.mask, dead, fpDiff, status });
    say(`MUT ${mu.id} lib/fmt_lib.fl:${mu.line} kill=${dead.map((d) => "b" + d).join(",") || "-"} mask=${t.mask} fp=${fpDiff.length === 0 ? "same" : "diff:" + fpDiff.join(",")} ${status}`);
  }

  say("");
  for (let i = 0; i < BITS; i++) {
    const k = killBy["b" + i];
    say(`BIT b${i} killed_by=${k.length} ids=${k.join(",") || "-"} ${k.length === 0 ? "VACUOUS" : ""}`);
    if (k.length === 0) bad = 1;
  }

  say("");
  const killed = rows.filter((r) => r.status === "KILLED").length;
  const survived = rows.length - killed;
  const eq = rows.filter((r) => r.status === "SURVIVED-EQ").length;
  const dark = rows.filter((r) => r.status === "SURVIVED-DARK").length;
  say(`DARK ${Object.keys(darkDomains).sort().map((d) => d + "(" + darkDomains[d] + ")").join(" ") || "-"}`);
  say(`SUM mutants=${rows.length} killed=${killed} survived=${survived} eq=${eq} dark=${dark}`);
  if (base.mask !== FULL || base.exit !== 42) { say("BASE-ROT"); bad = 1; }

  if (verify) {
    bad |= verifyThreeState(libText, say);
  }
  process.exit(bad ? 1 : 0);
}

function verifyThreeState(libText, say) {
  const libPath = path.join(LAB, LIBREL);
  const git = (a) => run("git", ["-C", LAB].concat(a));
  const before = git(["status", "--porcelain"]).out;
  const muts = [MUTANTS[0], MUTANTS[4], MUTANTS[12]];
  let bad = 0;
  say("");
  for (const mu of muts) {
    const mutText = libText.split(mu.from).join(mu.to);
    const refDir = path.join(os.tmpdir(), "f162-reach", "vref-" + mu.id);
    mirror(refDir, mutText, false);
    const ref = towerMask(refDir);
    say(`VERIFY 1/3 ${mu.id} lib/fmt_lib.fl:${mu.line} dirty`);
    fs.writeFileSync(libPath, mutText, "utf8");
    const dir1 = path.join(os.tmpdir(), "f162-reach", "v1-" + mu.id);
    mirror(dir1, fs.readFileSync(libPath, "utf8"), false);
    const t1 = towerMask(dir1);
    say(`VERIFY 2/3 ${mu.id} dirty mask=${t1.ok ? t1.mask : "fail"} exit=${t1.ok ? t1.exit : "-"} mirror_mask=${ref.ok ? ref.mask : "fail"}`);
    if (!t1.ok || !ref.ok || t1.mask === FULL || t1.mask !== ref.mask) { say(`VERIFY ${mu.id} dirty-not-red-or-mismatch FAIL`); bad = 1; }
    fs.writeFileSync(libPath, libText, "utf8");
    const dir2 = path.join(os.tmpdir(), "f162-reach", "v2-" + mu.id);
    mirror(dir2, fs.readFileSync(libPath, "utf8"), false);
    const t2 = towerMask(dir2);
    say(`VERIFY 3/3 ${mu.id} restored mask=${t2.ok ? t2.mask : "fail"} exit=${t2.ok ? t2.exit : "-"} expect=255/42`);
    if (!t2.ok || t2.mask !== FULL || t2.exit !== 42) { say(`VERIFY ${mu.id} restore-not-green FAIL`); bad = 1; }
  }
  const diff = git(["diff", "--name-only", "--", LIBREL]);
  const after = git(["status", "--porcelain"]).out;
  const leak = after.split(/\r?\n/).filter((l) => l && before.split(/\r?\n/).indexOf(l) < 0);
  say(`VERIFY clean lib_diff=${diff.out.trim() || "-"} status_leak=${leak.length ? leak.join("|") : "-"}`);
  if (leak.length !== 0 || diff.out.trim() !== "") bad = 1;
  return bad;
}

main();
