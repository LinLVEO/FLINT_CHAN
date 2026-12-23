# 总览

> **agent 原生环境。** IDE 是 agent 全链路开发环境。面向人类的 IDE 使用已被放弃，没有人类 IDE 路线。

FLINT_CHAN 是一门从零自建的实验性 Windows x64 编程语言与工具链。编译器 `hlc` 直接生成 x86-64 机器码并写出 PE 可执行文件。标准库是 FLINT_CHAN 源码，GUI 层自包含，当前校验链由 FLC 编写。

## 仓库里有什么

| 路径 | 是什么 |
|---|---|
| `hlc.exe` | 预构建的 Windows x64 编译器。要和同级 `lib\` 放在一起。 |
| `src/` | C 写的编译器本体：tokenize → parse → codegen → PE。 |
| `boot/` | 用 FLINT_CHAN 自己写的第二套编译器。 |
| `lib/` | 源码级标准库与 FLGUI。 |
| `tools/` | 原生 FLC 校验链：函数声明、探针、位图、日志和版本戳。 |
| `tools/ide/` | FLC 原生 IDE，[ACS](https://github.com/LinLVEO/ACS/blob/main/README.zh-CN.md) 的第一原型。 |
| `bitmap/` | 当前函数位图投影。 |
| `logs/` | 追加式修改日志。 |
| `skill/` | 校验系统的操作契约。 |
| `apps/jumpjoy/` | 语言看板游戏：跳一跳（JumpJoy）。 |
| `test/samples/` | `boot\verify.ps1` 使用的回归样本。 |
| `examples/` | 最小 FLINT_CHAN 程序。 |
| `site/` | 本站中英文文档源文件。 |

## 直接运行仓库自带的编译器

仅支持 Windows x64。仓库根目录已经带了编译器成品：

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` 从自身同级目录找 `lib\`。挪走编译器时把 `lib\` 一起挪走。从源码重建需要 MinGW-w64 `gcc`：

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

## 当前校验

当前链是 `tools/` 里的原生 FLC 工具链。它核对编译版本来源、函数声明与坐标、源码文本哈希、探针选择、位图和追加式日志。当前链没有样本层，也不依赖旧塔系统。

在仓库根目录运行公开入口：

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe validate --all
```

`validate --artifact <产物>` 额外核对带版本戳产物的编译器来源。产物是可选参数；不提供时版本戳步骤显示 unchecked，探针仍然运行。`--sources` 依赖产物的可选 `.stamp.json` 旁文件。

## 状态与限制

- 仅支持 Windows x64。
- 没有泛型、线程/并发、包管理；`module` / `import` v0 已存在。
- 安全方向——默认安全语义、显式 `unsafe`、切片、`defer`、代际句柄——仍在推进。
- 面向人类的 IDE 已明确不在计划内。目标用户是 AI agent。
- 当前原生链检查结构和来源，不证明行为等价；语义检查仍由测试和自举验证承担。

## 文档范围

本站覆盖项目总览、编译器架构、TIOW、原生工具和跳一跳语言看板。FLC 原生 IDE 原型在这里只做索引；[AIagent 代码工作台（ACS）](https://github.com/LinLVEO/ACS/blob/main/README.zh-CN.md) 的介绍与设计说明放在单独的 ACS 仓库。当前不提供人类语言教学。
