# FLINT_CHAN —— 探索 AI 时代新可能

**FLC（FLINT_CHAN 编译器）：一个自包含的 Windows x64 工具链——编译器、标准库、GUI 库与可执行断言系统——不借 LLVM、不借汇编器、不借链接器、不背 C 运行时。**

[English](README.md) | 中文

> **当前阶段：只开放给 AI agent。** 面向人类的 IDE 尚未完成；等 IDE 做完后，人类即可使用 FLINT_CHAN。

FLINT_CHAN 是一门面向 Windows x64 的实验性编程语言，探索 AI 时代的新可能。编译器直接把 FLINT_CHAN 源码变成 x86-64 机器码，并自己写出 PE 可执行文件。标准库就是 FLINT_CHAN 源码，直接 `include`；GUI 库自己绘制控件；行为由可执行断言检查，不靠注释。

## 仓库里有什么

- **`hlc.exe`** —— 仓库根目录直接附带 Windows x64 编译器成品。把它和 `lib\` 放在一起。
- **`src/`** —— C 写的第一套编译器：`tokenize → parse → codegen → PE`，十来个文件。
- **`boot/`** —— 用 FLINT_CHAN 自己写的第二套编译器；两套实现由差分门按行为对账。
- **`lib/`** —— 源码级标准库：字符串、编码、网络、HTTP、图像、音频、游戏支持、FLGUI。
- **`test/`** —— 旧的塔式 TIOW 落地：塔、位域、位图、门审和潮（全塔运行器）。
- **`tools/`** —— 原生 FLC 校验链：函数声明、位图、修改日志、版本戳和 `system-gate.exe`。
- **`apps/` 与 `games/`** —— 能跑的 FLINT_CHAN 程序，包括《雾海 MIST SEA》单文件演示及其离线 AVI 录制器。
- **`site/`** —— 中英双语项目文档站。它记录项目本身，不教人怎么学这门语言。

## 直接运行编译器

仅支持 Windows x64。仓库已经带了编译器成品：

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` 会从同级目录的 `lib\` 找标准库。挪走编译器时，把 `lib\` 一起挪走。

从源码重建需要 MinGW-w64 `gcc`：

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

版本戳默认开启：编译器会在可执行文件内嵌只读的 `.flcstmp` 节，写入 `hlc.exe` 的 SHA-256。默认不写旁文件；需要 `<输出>.stamp.json` 时显式加 `-stamp-json`，里面记录完整来源（编译器哈希、产物哈希、所有读入源码和参数）。`-stamp` 保留为兼容开关：

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# 可选：同时写旁文件并复核源码
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` 是原生 FLC 校验器：没有旁文件时核对内嵌编译器哈希和当前 `hlc.exe`；旁文件存在时额外核对产物哈希和源码清单，`--sources` 要求旁文件存在。版本戳只记录来源，正确性仍由塔和门审保证。

编译器版本查询是一个 FLC 程序，源码在 `tools\compiler-version.fl`，已知的 `<sha256> : <大版本号>_<YYYYMMDDHHMMSS>` 映射直接内嵌在源码里。用当前编译器编译后运行：

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

它先算当前目录下 `hlc.exe`（或第一个参数指定路径）的 SHA-256，再与自身 `.flcstmp` 节里记录的编译器哈希对比。不一致会打印 `self-old` 并退出 1，说明检查器自己是用旧编译器编译的。小改只更新时间戳后缀；当前版本是 `0.1_20261220213840`。

## 思考代替文字（TIOW）

TIOW 是一种方法：用可执行的检查、坐标和位图承载判断，让行为不在文字里腐烂。当前仓库有两套落地：`test/` 的旧塔式断言，以及 `tools/` 的原生 FLC 校验链。原生链的入口是 `tools\system-gate.exe`。

### 旧塔式实现

- 一个位指名 `文件 + 函数`，不存行号，不写描述。
- 塔是一个普通可运行测试程序。检查通过就点亮对应的位；声明的位全亮退出 `42`，否则退出码就是失败位的掩码。
- 函数改名或受覆盖的源码行变了，对应的位就熄灭；目标缺失或重复会报 `BITFIELD-INVALID`。
- 门审在临时副本里注入故障，证明检查确实会变红，同时不动源码和塔原件。
- `test/位图.json` 是塔头的投影。位图检查要求 `VERDICT consistent`，文字漂移为 0。

```powershell
node test\入口.mjs overview
node test\入口.mjs map
node test\入口.mjs tide --all
node test\入口.mjs gate f177_buf_le_writer
```

方法论与一个三位 JavaScript 小演示在独立的 [TIOW 仓库](https://github.com/LinLVEO/tiow)。

## 状态与限制

FLINT_CHAN 是实验，不是成品。

- 只支持 Windows x64。
- 没有泛型，没有线程/并发，没有包管理；两套编译器都已支持 `module` / `import` v0。
- 安全方向——默认安全语义、显式 `unsafe`、切片、`defer`、代际句柄——正在推进，尚未完成。
- **面向人类的 IDE 尚未完成。当前阶段由 AI agent 使用，待 IDE 完成后人类可用。暂不提供人类使用教学。**
- 仓库里是能跑的可执行判据；文档只做索引。

## 仓库地图

| 路径 | 是什么 |
|---|---|
| `hlc.exe` | 预构建的 Windows x64 编译器 |
| `src/` | C 写的编译器本体 |
| `boot/` | FLINT_CHAN 自举编译器 |
| `lib/` | 标准库与 FLGUI |
| `test/` | 旧塔式 TIOW 落地：塔、位图、门与回归测试 |
| `tools/` | 原生 FLC 校验链：函数声明、位图、日志、版本戳 |
| `apps/`、`games/` | FLINT_CHAN 应用与游戏 |
| `examples/` | 最小 FLINT_CHAN 程序 |
| `site/` | 中英双语文档站源文件 |
| `tools/` | 构建与资源辅助工具 |

## 文档站

<https://linlveo.github.io/FLINT_CHAN/>

站内包含项目总览、编译器架构与思考代替文字。语言和 API 的行为以仓库里的源码与可执行判据为准。

## 许可

源码 MIT（`LICENSE`）；文档 CC BY 4.0。
