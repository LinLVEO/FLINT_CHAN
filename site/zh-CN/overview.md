# 总览

> **当前阶段：只开放给 AI agent。** 面向人类的 IDE 尚未完成；等 IDE 做完后，人类即可使用 FLINT_CHAN。

FLINT_CHAN 是一门面向 Windows x64 的实验性编程语言与编译器工具链，从零自建，探索 AI 时代的新可能。编译器 `hlc` 直接生成 x86-64 机器码并自己写出 PE 可执行文件。标准库是 FLINT_CHAN 源码，GUI 库自绘控件，行为由可执行断言验证。

## 仓库里有什么

| 路径 | 是什么 |
|---|---|
| `hlc.exe` | 预构建的 Windows x64 编译器。要和同级 `lib\` 放在一起。 |
| `src/` | C 写的编译器本体：tokenize → parse → codegen → PE。 |
| `boot/` | 用 FLINT_CHAN 自己写的第二套编译器。 |
| `lib/` | 源码级标准库与 FLGUI。 |
| `test/` | 旧塔式 TIOW 落地：塔、位图、门审、回归测试。 |
| `tools/` | 原生 FLC 校验链：函数声明、位图、日志、版本戳。 |
| `tools/` | 来源戳与编译器版本查询工具，包括内嵌 `.flcstmp` 版本戳工具。 |
| `apps/`、`games/` | 能跑的 FLINT_CHAN 程序，包括《雾海 MIST SEA》演示。 |
| `examples/` | 最小 FLINT_CHAN 程序。 |
| `site/` | 本站，中英双语文档源文件。 |

## 直接运行仓库自带的编译器

仅支持 Windows x64。仓库根目录已经带了编译器成品：

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` 会从同级目录的 `lib\` 找标准库。挪走它时，把 `lib\` 一起挪走。从源码重建需要 MinGW-w64 `gcc`：

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

## 状态与限制

- 只支持 Windows x64。
- 没有泛型，没有线程/并发，没有包管理；`module` / `import` v0 已有。
- 安全方向——默认安全语义、显式 `unsafe`、切片、`defer`、代际句柄——正在推进，尚未完成。
- **面向人类的 IDE 尚未完成。当前阶段由 AI agent 使用，待 IDE 完成后人类可用。暂不提供人类使用教学。**
- 真值源是 `test/` 里能跑的判据；文档只做索引。

## 文档范围

本站只讲项目总览、编译器架构和思考代替文字。FLINT_CHAN 当前处于 AI agent 阶段，因此刻意不提供语言教学。
