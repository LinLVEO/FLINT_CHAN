# FLINT_CHAN —— 面向 agent 全链路开发的自包含工具链

**FLC（FLINT_CHAN 编译器）：一个自包含的 Windows x64 工具链——编译器、标准库、GUI 库与原生 FLC 校验——不借 LLVM、不借汇编器、不借链接器、不背 C 运行时。**

[English](README.md) | 中文

> **当前阶段：agent 原生。** IDE 是 agent 全链路开发环境。面向人类的 IDE 使用已被放弃，不是尚未完成的阶段。

FLINT_CHAN 是一门实验性 Windows x64 编程语言。编译器把 FLC 源码直接变成 x86-64 机器码，并自己写出 PE 可执行文件。标准库是 FLC 源码，GUI 层自包含，当前校验链由 FLC 编写。

## 仓库里有什么

- **`hlc.exe`** —— 仓库根目录直接附带的 Windows x64 编译器成品。把它和 `lib\` 放在一起。
- **`src/`** —— C 写的编译器：`tokenize → parse → codegen → PE`，以及诊断和版本戳支持。
- **`boot/`** —— 用 FLINT_CHAN 自己写的第二套编译器；两套实现由差分门按行为对账。
- **`lib/`** —— 源码级标准库：字符串、编码、网络、HTTP、图像、音频、GUI 与运行时支持。
- **`tools/`** —— 原生 FLC 校验链：函数声明、探针、位图、修改日志、编译器版本查询和版本戳。
- **`bitmap/`** —— 当前函数位图投影。
- **`logs/`** —— 追加式修改日志。
- **`skill/`** —— 校验系统的操作契约。
- **`apps/jumpjoy/`** —— 语言看板游戏：跳一跳（JumpJoy）。
- **`test/samples/`** —— `boot\verify.ps1` 使用的回归样本。
- **`examples/`** —— 最小 FLINT_CHAN 程序。
- **`site/`** —— 中英双语项目文档站。它记录项目本身，不教人怎么学这门语言。

## 直接运行编译器

仅支持 Windows x64。仓库已经带了编译器成品：

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` 从自身同级目录找 `lib\`。挪走编译器时把 `lib\` 一起挪走。从源码重建需要 MinGW-w64 `gcc`：

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

## 版本戳

版本戳默认开启：编译器在可执行文件内嵌只读 `.flcstmp` 节，写入 `hlc.exe` 的 SHA-256。默认不写旁文件；需要 `<输出>.stamp.json` 时显式加 `-stamp-json`，里面记录完整来源（编译器哈希、产物哈希、所有读入源码和参数）。`-stamp` 保留为兼容开关。

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# 可选：同时写旁文件并复核源码
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` 用当前 `hlc.exe` 核对内嵌编译器哈希；旁文件存在时额外核对产物哈希和源码清单。`--sources` 要求旁文件存在。`validate --artifact` 是可选参数；不提供时版本戳步骤显示 unchecked，探针仍然运行。

## 思考代替文字（TIOW）

TIOW 是一种方法：用可执行结构承载行为判断，减少对文字描述的依赖。仓库只是这种方法的实现，实现本身不另起名字。

当前落地是 `tools/` 下的原生 FLC 链：

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe validate --all
.\tools\system-gate.exe bitmap sync
.\tools\system-gate.exe log --kind function_decl --limit 20
```

- 函数声明记录 `文件 + 函数`、版本、文本哈希和永久坐标。
- 原生扫描器和探针报告缺失或重复声明、版本漂移、文本哈希漂移和坐标问题。
- 位图和修改日志是当前函数记录与声明变更历史的投影。
- 当前链没有样本层，也不依赖旧塔系统。它检查结构和来源，不证明行为等价；行为覆盖由 `boot\verify.ps1` 和 `test/samples/` 承担。
- 操作契约在 `skill/SKILL.md`。

## 语言看板

跳一跳（JumpJoy）是用 FLINT_CHAN 写的可玩 Windows 游戏：

```powershell
.\hlc.exe apps\jumpjoy\main.fl -o apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe -probe
```

## 状态与限制

FLINT_CHAN 是实验，不是成品。

- 只支持 Windows x64。
- 没有泛型，没有线程/并发，没有包管理；`module` / `import` v0 已存在。
- 安全方向——默认安全语义、显式 `unsafe`、切片、`defer`、代际句柄——正在推进。
- IDE 是 agent 全链路开发环境。面向人类的 IDE 使用已明确不在计划内。
- 仓库里的可执行判据是权威；文档只做索引。

## 仓库地图

| 路径 | 是什么 |
|---|---|
| `hlc.exe` | 预构建的 Windows x64 编译器 |
| `src/` | C 写的编译器本体 |
| `boot/` | FLINT_CHAN 自举编译器 |
| `lib/` | 标准库与 GUI 支持 |
| `tools/` | 原生 FLC 校验链 |
| `bitmap/` | 当前函数位图 |
| `logs/` | 追加式修改日志 |
| `skill/` | 校验系统操作契约 |
| `apps/jumpjoy/` | 语言看板游戏 |
| `test/samples/` | 自举回归样本 |
| `examples/` | 最小程序 |
| `site/` | 双语文档站 |

## 文档站

<https://linlveo.github.io/FLINT_CHAN/>

站内包含项目总览、编译器架构、TIOW、原生工具和跳一跳语言看板。语言和 API 的行为以仓库里的源码与可执行判据为准。

## 许可

源码 MIT（`LICENSE`）；文档 CC BY 4.0。
