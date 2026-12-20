# 编译器与验证

## 编译管线

`src/` 是 C 写的第一套编译器，不使用 LLVM、汇编器、链接器或 C 运行时。

```text
FLINT_CHAN 源码
  → tokenize.c
  → parse.c        语法、语义检查、AST
  → codegen.c      x86-64 机器码
  → pe.c           PE 头、段、导入表、重定位
  → .exe
```

- `src/flint.h`：token、类型、节点种类与硬限制。
- `src/tokenize.c`、`src/parse.c`、`src/slotmap.c`、`src/codegen.c`、`src/pe.c`、`src/debug.c`。
- `src/diag_ids.h` 与 `src/diag_help.h`：诊断码与 `--explain` 帮助。
- `src/main.c`：命令行、include 展开与管线驱动。

## 自举

`boot/` 是用 FLINT_CHAN 自己写的第二套实现：`b1_token.fl`、`b1_parse.fl`、`b1_emit.fl` 以及配套的 `lib_*.fl`。C 编译器与自举编译器由差分门按行为对账——同源编译、运行、比较——不要求产物逐字节相同。

自举端的类型宇宙比真编译器窄；已知差异由差分门记录，`boot/verify.ps1` 负责自举验证。

## 思考代替文字

思考代替文字是用可执行证据验证编译器与库的方法。旧塔式实现在 `test/`，原生 FLC 校验链在 `tools/`；入口与失败模型见[思考代替文字断言](./tiow.md)。

## 主要检查

| 检查 | 命令 | 预期 |
|---|---|---|
| 位图一致性 | `node test\入口.mjs map` | `VERDICT consistent`，文字漂移为 0 |
| 全塔 | `node test\入口.mjs tide --all` | 所有注册塔退出 42 |
| 门审 | `node test\入口.mjs gate <tower>` | `GATE-SUMMARY` 全过 |
| 语言边界 | `test\边界探针.ps1` | 合法探针能编过；非法探针硬错；缺口为 0 |
| 双端一致 | `test\差分门.ps1` | 两套编译器没有新增分歧 |
| 自举 | `boot\verify.ps1` | 全过，含不动点 |
| FLGUI 回归 | `test\flgui-verify.ps1` | 全过 |

## 安全方向

方向是默认安全语义 + 显式 `unsafe`；不是完整借用检查器，也不使用 C++ 式析构。正在做或计划中的机制包括不透明指针、带长度检查的切片、`defer`、Arena 分配、`struct_pool` 代际句柄，以及自产机器码插入的除零、空指针、越界陷阱。

这些机制是计划中或部分完成，还不是已完成的保证。
