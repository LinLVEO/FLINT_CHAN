// f156_cli_contract.js -- f156 塔：hlc.exe 对外 CLI 契约（行为面判据）。
// 建立者：4 号守塔人（keeper-4，2026-12-14）。编号接 f155。
//
// 守的点（文件 + 函数名，只此一处）：
//   src\main.c :: main       的 CLI 解析分支（`argc < 2` 早退 / `-t` 分支 / `-o` 分支 / 未知参数落到 else 兜底）
//   src\main.c :: usage      用法文要不要吐、往哪个流吐
//   src\main.c :: default_out 默认产物路径的推导规则（截最后一个 '.' 后追加 ".exe"）
//
// 为什么这盏塔是 JS 而不是 .fl：被判的是**子进程行为 + 文件系统副作用**（退出码、stdout/stderr 归属、
//   "跑完目录里有没有多出文件"、产物是不是真 PE、产物跑起来返回几）。FLC 里没有 spawn / readdir，
//   用 .fl 写只能把结论手抄成常量 —— 那是把现状抄成契约。所以判据落 JS，载荷仍是 .fl（f156_payload.fl）。
//
// 期望值出处（**全部来自 src\main.c 的代码行 + 载荷源码本身，一律不抄注释**）：
//   noArgExit  = 1         main.c:820  `if (argc < 2) { usage(); return 1; }`
//   tExit      = 0         main.c:914  `if (tok_only) { print_tokens(all); return 0; }`
//   helpExit   = 0         main.c:868  `else if (strcmp(argv[i],"--help")==0 || strcmp(argv[i],"-h")==0) { usage(); return 0; }`
//   payloadExit= 7         f156_payload.fl 里 `int main() { return 7; }`
//   defaultSfx = ".exe"    main.c:119-126 default_out：`strrchr(out,'.')` 处截断，再 strncat ".exe"
//   用法走 stderr          main.c:173-175 usage() 全部 fprintf(stderr, ...)，没有一处 printf
//   用法必含 "-t"          main.c:176  `"  -t         只做词法分析，打印 token 流\n"`
//   未知参数不被忽略       main.c:877-880 `else { ... files[nfiles++] = argv[i]; }` —— 未知开关被当成源文件，
//                          随后 load_unit 打不开 → main.c 报「无法打开文件 <token> [E-GEN-D55C]」并非零退出。
//                          「不被静默吞掉」= 非零退出 **且** 报错文本里点名那个 token；不是"必须报 unknown option"。
//
// 判据（7 位掩码，每位独立）：judge() 返回 { mask, ok }，ok = (mask === 127)；
//   **本模块不设进程退出码**（没有 process.exit / exitCode），绿红由调用方（run-tests.js 的 check）判；
//   mask 本身的用途是定位灭的是哪一位（bit0..bit6 → 1,2,4,8,16,32,64）。
//   bit0 (1)   -t 零写入 + 真解析：退出 0、隔离目录递归快照前后完全一致、stdout 含 f156_marker
//   bit1 (2)   无参 → 用法：退出 1、stdout 空、stderr 含「用法」且含 "-t"
//   bit2 (4)   --help / -h → 用法：两个拼写都退出 0、stderr 都含「用法」
//   bit3 (8)   未知参数 `-zzz`：非零退出、输出文本点名 `-zzz`、隔离目录零写入
//   bit4 (16)  -o 生效：`-o named.exe` → 退出 0、named.exe 存在且 MZ 头、跑起来退出码 == 7
//   bit5 (32)  默认产物：`hlc payload.fl` → 同目录 payload.exe 存在且跑起来 == 7，且**不**建 build\ 子目录
//   bit6 (64)  反空转：(a) payloadExit != 0（"跑通"不能靠默认 0）(b) -t 输出行数 >= 12 且含 f156_marker 与 main
//                        (c) 零写入探针的快照本身非空（否则"前后都为空"会假绿）
//
// 用法（唯一入口，run-tests.js 注册块与体检脚本都调这一个，避免两边验的不是同一份逻辑）：
//   const { judge } = require("./f156_cli_contract.js");
//   const r = judge(hlcPath, { tmp: 临时根 });   // -> { mask, ok, bits: [{bit,name,on,detail}], log }
//   expect 项可覆盖（负例自证用）：judge(hlc, { expect: { noArgExit: 0 } })

"use strict";
const { spawnSync } = require("child_process");
const fs = require("fs");
const path = require("path");
const os = require("os");

const PAYLOAD_FILE = "f156_payload.fl";
const PAYLOAD_IN_DIR = "payload.fl";     // 隔离目录里用的名字（避免与 facts 里的原件路径混淆）
const NAMED_OUT = "named.exe";           // bit4 的 -o 目标
const UNKNOWN_ARG = "-zzz";              // bit3 的未知开关（保证不与任何已知开关同前缀语义）

// 期望值表：全部来自 src\main.c 代码行 + 载荷源码，见文件头出处表。
const EXPECT = {
  tExit: 0,             // main.c:914
  noArgExit: 1,         // main.c:820
  helpExit: 0,          // main.c:868
  payloadExit: 7,       // f156_payload.fl
  tokMinLines: 12,      // 载荷实测 19 行非空 token 输出（2026-12-14 实测），阈值取 12 留余量
  defaultSuffix: ".exe",// main.c:119-126
};

const PAYLOAD_PATH = path.join(__dirname, PAYLOAD_FILE);

// —— 子进程：显式 pipe 两个流，非零退出不当异常 ——
//   为什么用 spawnSync 而不是 execFileSync：execFileSync **只在失败时**才给出 stderr，
//   成功路径上 stderr 被丢掉。而本塔要判的恰恰是"用法走 stderr、stdout 必须空"（bit1/bit2），
//   用 execFileSync 会让 bit2（--help 退出 0 且用法在 stderr）永远假红 —— 第一版就踩了这个坑。
function spawn(exe, args, cwd) {
  const r = spawnSync(exe, args, { cwd, encoding: "utf8", timeout: 20000, windowsHide: true });
  const stdout = r.stdout || "";
  const stderr = r.stderr || "";
  if (r.error) {
    // 启动失败 / 超时 / 被杀：一律给字符串哨兵，永不等于任何数字期望值（沿用 run-tests.js 的口径）
    const why = r.signal || r.error.code || "spawn-failed";
    return { code: r.error.code === "ETIMEDOUT" ? "<超时/被杀>" : "<启动失败:" + why + ">", stdout, stderr };
  }
  let c = r.status;
  if (c === null || c === undefined) return { code: "<无退出码>", stdout, stderr };
  if (c > 0x7fffffff) c -= 0x100000000;   // node 在 Windows 上报无符号 32 位
  return { code: c, stdout, stderr };
}

// —— 目录递归快照：只记 类型/相对路径/大小。"-t 零写入"就是靠它前后字符串相等 ——
function snap(dir) {
  const out = [];
  (function walk(d) {
    let ents;
    try { ents = fs.readdirSync(d, { withFileTypes: true }); } catch (e) { return; }
    ents.sort((a, b) => (a.name < b.name ? -1 : a.name > b.name ? 1 : 0));
    for (const e of ents) {
      const p = path.join(d, e.name);
      const rel = path.relative(dir, p).split(path.sep).join("/");
      if (e.isDirectory()) { out.push("D " + rel); walk(p); }
      else {
        let size = -1;
        try { size = fs.statSync(p).size; } catch (err) { /* 读不到尺寸也要记条目 */ }
        out.push("F " + rel + " " + size);
      }
    }
  })(dir);
  return out.join("\n");
}

function mkIsolated(root, tag) {
  const d = path.join(root, "f156_" + tag);
  fs.rmSync(d, { recursive: true, force: true });
  fs.mkdirSync(d, { recursive: true });
  fs.copyFileSync(PAYLOAD_PATH, path.join(d, PAYLOAD_IN_DIR));
  return d;
}

function isMz(p) {
  try {
    const b = fs.readFileSync(p);
    return b.length > 64 && b[0] === 0x4d && b[1] === 0x5a;   // "MZ"
  } catch (e) { return false; }
}

// —— 判据主体 ——
function judge(hlcPath, opts) {
  opts = opts || {};
  const E = Object.assign({}, EXPECT, opts.expect || {});
  const root = opts.tmp || path.join(os.tmpdir(), "f156_tower_" + process.pid);
  fs.mkdirSync(root, { recursive: true });

  const bits = [];
  const log = [];
  const say = (s) => { log.push(s); };
  const mark = (bit, name, on, detail) => { bits.push({ bit, name, on: !!on, detail: detail || "" }); say(`  ${on ? "✅" : "❌"} bit${bit} ${name}${detail ? "｜" + detail : ""}`); };

  // ── bit0：-t 零写入 + 真解析 ──
  {
    const d = mkIsolated(root, "t");
    const before = snap(d);
    const r = spawn(hlcPath, ["-t", PAYLOAD_IN_DIR], d);
    const after = snap(d);
    const sawMarker = /f156_marker/.test(r.stdout);
    const on = r.code === E.tExit && before === after && sawMarker;
    const diff = before === after ? "" : `新增/变化=[${after === before ? "" : after.split("\n").filter(x => !before.split("\n").includes(x)).join(" ; ")}]`;
    mark(0, "-t 零写入（目录快照前后相等）", on, `出口=${r.code} 期望=${E.tExit} 快照同=${before === after} 见marker=${sawMarker} ${diff}`.trim());
    say(`     -t stdout 前 2 行：${r.stdout.split("\n").slice(0, 2).join(" / ").trim()}`);
  }

  // ── bit1：无参 → 用法 + 退出 1（用法走 stderr，stdout 必须空）──
  {
    const d = mkIsolated(root, "noarg");
    const r = spawn(hlcPath, [], d);
    const on = r.code === E.noArgExit && r.stdout.trim() === "" && /用法/.test(r.stderr) && /-t/.test(r.stderr);
    mark(1, "无参 → 用法(stderr) + 退出 1", on, `出口=${r.code} 期望=${E.noArgExit} stdout空=${r.stdout.trim() === ""} 用法=${/用法/.test(r.stderr)} 含-t=${/-t/.test(r.stderr)}`);
    say(`     stderr 首行：${(r.stderr.split("\n")[0] || "").trim()}`);
  }

  // ── bit2：--help 与 -h 同一分支 → 用法 + 退出 0 ──
  {
    const res = [];
    for (const flag of ["--help", "-h"]) {
      const d = mkIsolated(root, "help" + flag.replace(/-/g, ""));
      const r = spawn(hlcPath, [flag], d);
      res.push({ flag, code: r.code, usage: /用法/.test(r.stderr) });
    }
    const on = res.every(x => x.code === E.helpExit && x.usage);
    mark(2, "--help / -h → 用法 + 退出 0", on, res.map(x => `${x.flag}:出口=${x.code} 用法=${x.usage}`).join(" "));
  }

  // ── bit3：未知参数不被静默吞掉（非零退出 + 点名该 token + 零写入）──
  {
    const d = mkIsolated(root, "unk");
    const before = snap(d);
    const r = spawn(hlcPath, [UNKNOWN_ARG], d);
    const after = snap(d);
    const txt = r.stdout + r.stderr;
    const named = txt.includes(UNKNOWN_ARG);
    const on = typeof r.code === "number" && r.code !== 0 && named && before === after;
    mark(3, "未知参数 -zzz 不被静默吞（非零 + 点名）", on, `出口=${r.code} 点名=${named} 零写入=${before === after}`);
    say(`     报错首行：${(txt.split("\n")[0] || "").trim()}`);
  }

  // ── bit4：-o 确实生成指定产物，且是真 PE、跑起来是载荷值 ──
  {
    const d = mkIsolated(root, "o");
    const r = spawn(hlcPath, ["-o", NAMED_OUT, PAYLOAD_IN_DIR], d);
    const p = path.join(d, NAMED_OUT);
    const exists = fs.existsSync(p);
    const mz = exists && isMz(p);
    const run = exists ? spawn(p, [], d) : { code: "<不存在>" };
    const on = r.code === 0 && exists && mz && run.code === E.payloadExit;
    mark(4, "-o 生成指定产物（真 PE + 载荷退出码）", on, `编出口=${r.code} 存在=${exists} MZ=${mz} 跑=${run.code} 期望=${E.payloadExit}`);
  }

  // ── bit5：默认产物 = <基名>.exe（default_out 规则），且不建 build\ ──
  {
    const d = mkIsolated(root, "def");
    const r = spawn(hlcPath, [PAYLOAD_IN_DIR], d);
    const dot = PAYLOAD_IN_DIR.lastIndexOf(".");
    const base = dot > 0 ? PAYLOAD_IN_DIR.slice(0, dot) : PAYLOAD_IN_DIR;
    const expectName = base + E.defaultSuffix;
    const p = path.join(d, expectName);
    const exists = fs.existsSync(p);
    const run = exists ? spawn(p, [], d) : { code: "<不存在>" };
    const buildDir = fs.existsSync(path.join(d, "build"));
    const on = r.code === 0 && exists && run.code === E.payloadExit && !buildDir;
    mark(5, "默认产物 <基名>" + E.defaultSuffix + "（且不建 build\\）", on,
      `编出口=${r.code} 期望文件=${expectName} 存在=${exists} 跑=${run.code} 建了build=${buildDir}`);
    say(`     目录内文件：${fs.readdirSync(d).join(",")}`);
  }

  // ── bit6：反空转（期望值非 0 / -t 真打出体量相符的 token / 零写入快照非空）──
  {
    const d = mkIsolated(root, "spin");
    const before = snap(d);
    const r = spawn(hlcPath, ["-t", PAYLOAD_IN_DIR], d);
    const lines = r.stdout.split("\n").filter(s => s.trim() !== "").length;
    const a = E.payloadExit !== 0;
    const b = lines >= E.tokMinLines && /f156_marker/.test(r.stdout) && /main/.test(r.stdout);
    const c = before.split("\n").filter(s => s.trim() !== "").length > 0;
    const on = a && b && c;
    mark(6, "反空转（期望非 0 / token 体量 / 快照非空）", on, `期望退出=${E.payloadExit} 非零=${a} token行=${lines}>=${E.tokMinLines}:${b && lines >= E.tokMinLines} 快照非空=${c}`);
  }

  // bit 存的是**位序号**（0..6），掩码值才是 1<<bit —— 第一版直接 `m | x.bit`，结果七位全亮却得到 0|1|2|…|6 = 7，假红。
  const mask = bits.reduce((m, x) => m | (x.on ? (1 << x.bit) : 0), 0);
  const ok = mask === 127;
  try { fs.rmSync(root, { recursive: true, force: true }); } catch (e) { /* 清理是卫生，不是判据 */ }
  return { mask, ok, bits, log };
}

module.exports = { judge, EXPECT, PAYLOAD_FILE, PAYLOAD_IN_DIR, UNKNOWN_ARG, NAMED_OUT, PAYLOAD_PATH, snap };
