"use strict";
// f157 scope driver：编译塔 → 在隔离根上跑 → 逐条变异 → 证明会红 → 还原必绿。
// 隔离根 = test/tmp/f157/root，四个被读的源文件全部复制进去，生产文件零改动。
const { spawnSync } = require("child_process");
const fs = require("fs");
const path = require("path");

const LAB = path.resolve(__dirname, "..", "..");
const HLC = path.join(LAB, "hlc.exe");
const TOWER = path.join(__dirname, "f157_arg_ceiling.fl");
const WORK = path.join(LAB, "test", "tmp", "f157");
const ROOT = path.join(WORK, "root");
const EXE = path.join(WORK, "tower.exe");

const SRC = ["src/flint.h", "src/parse.c", "src/codegen.c", "boot/lib_parse.fl"];

function sh(cmd, args, cwd) {
  const r = spawnSync(cmd, args, { cwd, encoding: "utf8", timeout: 30000, windowsHide: true, stdio: ["ignore", "pipe", "pipe"] });
  const out = (r.stdout || "") + (r.stderr || "");
  if (r.error) return { code: "<spawn:" + (r.error.code || r.signal) + ">", out };
  let c = r.status;
  if (c === null || c === undefined) return { code: "<no-exit>", out };
  if (c > 0x7fffffff) c -= 0x100000000;
  return { code: c, out };
}

function stage() {
  fs.rmSync(WORK, { recursive: true, force: true });
  for (const rel of SRC) {
    const dst = path.join(ROOT, rel);
    fs.mkdirSync(path.dirname(dst), { recursive: true });
    fs.copyFileSync(path.join(LAB, rel), dst);
  }
}

function mutate(rel, from, to, times) {
  const p = path.join(ROOT, rel);
  const s = fs.readFileSync(p, "utf8");
  const n = s.split(from).length - 1;
  if (n !== (times === undefined ? 1 : times)) throw new Error(`变异落点不符：${rel} 命中 ${n} 次 "${from}"`);
  fs.writeFileSync(p, s.split(from).join(to));
}

function restore(rel) {
  fs.copyFileSync(path.join(LAB, rel), path.join(ROOT, rel));
}

function build() {
  fs.mkdirSync(WORK, { recursive: true });
  const r = sh(HLC, ["-o", EXE, TOWER], LAB);
  if (!fs.existsSync(EXE)) throw new Error("塔编译失败：" + r.out.slice(0, 200));
  return r;
}

function run() {
  return sh(EXE, [], ROOT);
}

function scopeOf(out) {
  return out.split(/\r?\n/).filter((l) => l.startsWith("SCOPE ") || l.startsWith("CENSUS ") || l.startsWith("ARITY "));
}

function expect(tag, r, want) {
  const m = /f157 mask=(\d+)/.exec(r.out);
  const got = m ? Number(m[1]) : null;
  const ok = r.code === want && got === (want === 42 ? 31 : want);
  if (!ok) throw new Error(`${tag} 期望 ${want}（mask ${want === 42 ? 31 : want}），实测 code=${r.code} mask=${got}\n${r.out}`);
  return { tag, code: r.code, mask: got };
}

const cases = [];

function main() {
  const t0 = process.hrtime.bigint();
  stage();
  build();
  const base = run();
  const t1 = process.hrtime.bigint();
  const first = expect("基线（真源码副本）", base, 42);
  cases.push(first);

  if (process.argv.includes("--gate")) {
    console.log(scopeOf(base.out).join("\n"));
    console.log(`f157 ${first.code === 42 ? "GREEN" : "RED"} mask=${first.mask}`);
    process.exit(first.code === 42 ? 0 : 1);
  }

  // M1：只把 boot 的上限抬高 → 双端不一致
  mutate("boot/lib_parse.fl", "if (nargs > 32)", "if (nargs > 33)");
  cases.push(expect("M1 boot 32→33（只有一端动）", run(), 29));
  restore("boot/lib_parse.fl");

  // M2：两端一起抬 → 关系仍成立，必须仍绿（守关系不守数值）
  mutate("boot/lib_parse.fl", "if (nargs > 32)", "if (nargs > 33)");
  mutate("src/flint.h", "#define FUNC_MAX_ARGS 32", "#define FUNC_MAX_ARGS 33");
  cases.push(expect("M2 两端同时 32→33（关系仍成立）", run(), 42));
  restore("boot/lib_parse.fl");
  restore("src/flint.h");

  // M3：codegen 暂存数组退回写死字面量 → 单点定义破
  mutate("src/codegen.c", "Node *args[FUNC_MAX_ARGS];", "Node *args[32];");
  cases.push(expect("M3 codegen 数组[宏]→[32]", run(), 14));
  restore("src/codegen.c");

  // M4：parse.c 里长出裸上限 → 上限多出第二个来源
  mutate("src/parse.c", "int main(", "int f157_dead(int nargs) { if (nargs >= 32) { return -99; } return 0; }\nint main(");
  cases.push(expect("M4 parse.c 长出裸 nargs>=32", run(), 27));
  restore("src/parse.c");

  // M5：hlc 宏抬高、boot 不动 → 与 M1 反方向
  mutate("src/flint.h", "#define FUNC_MAX_ARGS 32", "#define FUNC_MAX_ARGS 64");
  cases.push(expect("M5 flint.h 32→64（boot 不动）", run(), 29));
  restore("src/flint.h");

  // M6：抽掉一所被照的文件 → 响亮失败，不许静默绿
  fs.unlinkSync(path.join(ROOT, "src/parse.c"));
  cases.push(expect("M6 删掉 parse.c", run(), 10));
  restore("src/parse.c");

  const again = run();
  cases.push(expect("还原后", again, 42));

  console.log(scopeOf(base.out).join("\n"));
  for (const c of cases) console.log(`  ${String(c.code).padStart(3)}  mask=${String(c.mask).padStart(2)}  ${c.tag}`);
  const ms = Number((t1 - t0) / 1000000n);
  console.log(`f157 SCOPE GREEN  cases=${cases.length}  first=42  build+run=${ms}ms`);
}

main();
