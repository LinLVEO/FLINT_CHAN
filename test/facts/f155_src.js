// f155_src.js -- f155 不变量塔的「取数面」：唯一知道源码形状的地方。
//
// 为什么单独一个模块：塔要守的是**两份源码里的常量相等**，不是某个程序的运行行为。
// 读取形状（正则）只有这一处，run-tests.js 的注册块和体检脚本都调它 —— 否则体检会验一份
// 手抄逻辑，门里跑的却是另一份，两边永远对不上。
//
// 纪律：
//   1. 每个站点必须**恰好命中** expected 次。0 次（源码被改写/正则过期）和多于 expected 次
//      （多出第三份拷贝）都记成 error，由调用方判红 —— 绝不"抽不到就当 0 用"。
//   2. 期望值不从注释里取：三处注释都出现过与代码不符的历史（lib_parse.fl:848 的 "sf[1]=514"
//      实为 struct 数上限配套；flint.h:245 与 parse.c:4654 的文案各自独立会漂）。
//   3. 这里不做任何数值判断（不写 128）。相等关系在 f155_struct_ceiling.fl 里由 hlc 执行。

"use strict";
const fs = require("fs");
const path = require("path");

// 站点表：name -> { file, re, expected }
//   BOOT_FIELD_MAX  boot\lib_parse.fl :: parse_program 的字段上限判断（拒绝第 N+1 个字段的那一行）
//   BOOT_STRUCT_MAX boot\lib_parse.fl :: st_add 的 struct 数上限（表头区 128 个槽）
//   BOOT_SF1        boot\lib_parse.fl :: parse_program 里 sf[1]（字段区起点）的初始化字面量
//   HDR_FIELDS_N    src\flint.h :: Struct 结构体的 `StructField fields[N]` 容量
//   PARSEC_NF1/2    src\parse.c 两条 struct 声明路径上的同一个上限判断（按出现顺序编号）
const SITES = [
  { name: "BOOT_FIELD_MAX",  file: "boot/lib_parse.fl", re: /if \(st_nfields\(p, sid\) >= (\d+)\) return -197;/g, expected: 1 },
  { name: "BOOT_STRUCT_MAX", file: "boot/lib_parse.fl", re: /if \(sid >= (\d+)\) return -1;/g, expected: 1 },
  { name: "BOOT_SF1",        file: "boot/lib_parse.fl", re: /sf\[1\] = (\d+);/g, expected: 1 },
  { name: "HDR_FIELDS_N",    file: "src/flint.h",       re: /StructField\s+fields\[(\d+)\]/g, expected: 1 },
  { name: "PARSEC_NF",       file: "src/parse.c",       re: /if \(s->nfields >= (\d+)\)/g, expected: 2 },
];

// root 默认 = 仓库根（test/facts 的上两层）；体检时指向 %TEMP% 下的镜像树，避免碰生产文件。
const DEFAULT_ROOT = path.join(__dirname, "..", "..");

function extract(root) {
  root = root || DEFAULT_ROOT;
  const values = {};
  const errors = [];
  const raw = {};
  for (const site of SITES) {
    const p = path.join(root, site.file);
    let text;
    try { text = fs.readFileSync(p, "utf8"); }
    catch (e) { errors.push(`${site.name}: 读不到 ${site.file}（${e.code}）`); continue; }
    raw[site.name] = text;
    const hits = [];
    let m;
    site.re.lastIndex = 0;
    while ((m = site.re.exec(text)) !== null) hits.push({ v: parseInt(m[1], 10), at: text.slice(0, m.index).split("\n").length });
    if (hits.length !== site.expected) {
      errors.push(`${site.name}: ${site.file} 命中 ${hits.length} 次，应为 ${site.expected} 次（行号 ${hits.map(h => h.at).join(",") || "无"}）`);
      continue;
    }
    if (site.name === "PARSEC_NF") {
      values.PARSEC_NF1 = hits[0].v;
      values.PARSEC_NF2 = hits[1].v;
      values._lines = values._lines || {};
      values._lines.PARSEC_NF1 = hits[0].at;
      values._lines.PARSEC_NF2 = hits[1].at;
    } else {
      values[site.name] = hits[0].v;
      values._lines = values._lines || {};
      values._lines[site.name] = hits[0].at;
    }
  }
  return { root, values, errors, _raw: raw };
}

const PLACEHOLDERS = [
  "F155_BOOT_FIELD_MAX", "F155_HDR_FIELDS_N", "F155_PARSEC_NF1", "F155_PARSEC_NF2",
  "F155_BOOT_STRUCT_MAX", "F155_BOOT_SF1",
];
const KEY_OF = {
  F155_BOOT_FIELD_MAX: "BOOT_FIELD_MAX", F155_HDR_FIELDS_N: "HDR_FIELDS_N",
  F155_PARSEC_NF1: "PARSEC_NF1", F155_PARSEC_NF2: "PARSEC_NF2",
  F155_BOOT_STRUCT_MAX: "BOOT_STRUCT_MAX", F155_BOOT_SF1: "BOOT_SF1",
};

// 把占位符换成具体数字。任何缺失的键 -> 抛错（宁可炸，不要静默留占位符）。
function render(values) {
  const tpl = fs.readFileSync(path.join(__dirname, "f155_struct_ceiling.fl"), "utf8");
  let out = tpl;
  for (const ph of PLACEHOLDERS) {
    const k = KEY_OF[ph];
    const v = values[k];
    if (typeof v !== "number" || !isFinite(v)) throw new Error(`render: 缺少数值 ${k}（${ph}）`);
    out = out.split(ph).join(String(v));
  }
  if (/F155_/.test(out)) throw new Error("render: 仍残留占位符（PLACEHOLDERS 表与实际文件不同步）");
  return out;
}

// 行为面的样本源：n 个 int 字段的 struct。用途见 run-tests.js 的「行为面」判据。
function structSource(n) {
  let s = `struct Ps${n} {\n`;
  for (let i = 0; i < n; i++) s += `  int f${i};\n`;
  s += `}\nint main() { return 3; }\n`;
  return s;
}

module.exports = { extract, render, structSource, SITES, PLACEHOLDERS, DEFAULT_ROOT };
