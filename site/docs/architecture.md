# 编译器与迷雾海

## 编译管线

`src\` 是编译器本体（C 写），流程一条线：

```
源文件 → tokenize（词法） → parse（语法 + 语义检查 + AST）
       → codegen（x86-64 机器码） → pe（PE 头/段/导入表/重定位） → .exe
```

- `src\flint.h`：`TokenKind`、`Type`、`NodeKind`、硬限制 `#define`
- `src\tokenize.c`：词法；`src\parse.c`：语法、语义、`-strict` 检查
- `src\codegen.c`：机器码生成（含栈探针、调用约定、宏展开）；`src\pe.c`：产物组装
- `src\main.c`：命令行、include 展开、管线驱动
- `src\diag_ids.h` / `src\diag_help.h`：诊断码表与 `--explain` 文案

## 自举

`boot\` 是第二份实现，用 FLINT 自己写（`b1_token.fl`、`b1_parse.fl`、`b1_emit.fl` 以及 `lib_*.fl`）。它跟 C 写的 `hlc` 并存，一致性由 `test\差分门.ps1` 按**行为**（同源编译、运行、比较）对账，不要求产物逐字节相同。自举验证在 `boot\verify.ps1`。

`boot\` 的类型宇宙比真 flint 窄，缺少的特性在 `boot\lib_parse.fl` 里能看出来；差分门记录已知差异。

## 迷雾海（塔 / 位域 / 位图 / 门审）

一套让「改编译器/库之后有没有改坏」可验证的断言系统。完整方法论、英文主稿与中文镜像在独立仓库：[LinLVEO/mistsea](https://github.com/LinLVEO/mistsea)；本仓库是它的第一份实装。

- **塔**：`test\facts` 下带位域头的文件，头格式 `// bitN <文件> <函数>`。塔样本全部位亮时退出 `42`。
- **位图**：`test\位图.json` 是唯一索引，记录哪些源码函数被哪些塔位覆盖。
- **门审**：`test\门审.ps1 -Tower <tower>` 在临时副本上做变异（INVALID / FILE-MISSING），证明位域真的会抓错。
- **位图校验**：`test\位图.ps1` 要求 `VERDICT consistent`、文字漂移 0。

常用入口：

```powershell
node test\入口.mjs 迷雾海
node test\入口.mjs find --fn <名字>
node test\入口.mjs show <塔位>
pwsh -NoProfile -ExecutionPolicy Bypass -File test\位图.ps1
```

## 门清单

| 门 | 命令 | 期望 |
|---|---|---|
| 语言边界 | `test\边界探针.ps1` | ok 编过 / wall 硬错 / gap 为 0 |
| 双端一致 | `test\差分门.ps1` | 新增分歧 0 |
| 产物等价 | `test\等价门.ps1` | 指纹变更必须带 reason |
| 自举 | `boot\verify.ps1` | 全绿（含不动点） |
| 全塔 | `test\tower-verify.ps1` | 全部编译 + 退出 42 |
| 位图 | `test\位图.ps1` | consistent、文字漂移 0 |
| FLGUI | `test\flgui-verify.ps1` | 全绿 |

## 安全方向（在设计中）

大方向：「默认安全 + 显式 unsafe」；不引入完整借用检查器，也不上 C++ 式析构。计划中的机制：不透明指针、带长度检查的胖切片、`defer`（AST 逆序展开）、Arena 分配、`struct_pool` 代际句柄、自产机器码插陷阱（除零/空指针/越界）。细节与取舍见[闲话：AI 时代的新范式](../notes/ai-era.md)。
