# 全景索引

FLINT（打火石）是一门在 AI 时代探索新范式的语言：一个自己产 x86-64 机器码、自己写 PE 的 Windows x64 编译器，一套源码级标准库与自绘 GUI，以及一套用可执行判据钉住行为的工程方法。

## 从这里读

| 你想知道的 | 去哪 |
|---|---|
| 这个项目想干什么 | [闲话：AI 时代的新范式](../notes/ai-era.md) |
| 为什么自己写一门语言 | [闲话：为什么自己写一门语言](../notes/why-flint.md) |
| 怎么把编译器跑起来 | [快速上手](../docs/start.md) |
| 语言现在有什么 | [语言参考](../docs/language.md) |
| 标准库有哪些模块 | [标准库](../docs/stdlib.md) |
| 怎么写界面 | [FLGUI](../docs/flgui.md) |
| 编译器结构、自举与测试 | [编译器与迷雾海](../docs/architecture.md) |
| 迷雾海是什么、为什么 | [迷雾海 Mistsea（独立仓库）](https://github.com/LinLVEO/mistsea) |

## 仓库地图

| 路径 | 是什么 |
|---|---|
| `src\` | 编译器本体（C 写，tokenize → parse → codegen → pe） |
| `boot\` | 自举端（用 FLINT 写） |
| `lib\` | 标准库与库（`.fl` 源码） |
| `apps\` | 能跑的应用（编辑器、游戏、工具） |
| `games\` | 游戏项目与数据 |
| `examples\` | 最小示例（hello 等） |
| `test\` | 塔、探针、位图、门 |
| `site\` | 本站（VitePress） |

## 外部

- FLC 仓库（编译器、标准库与迷雾海实装）：<https://github.com/LinLVEO/FLINT_CHAN>
- 迷雾海仓库（方法论、英文主稿与中文镜像）：<https://github.com/LinLVEO/mistsea>
- 许可：源码 MIT（`LICENSE`），文档 CC BY 4.0
