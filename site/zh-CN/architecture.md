# 编译器与校验

## 编译管线

`src/` 是原始的 C 编译器，不使用 LLVM、汇编器、链接器，也不依赖 C 运行时。

```text
FLINT_CHAN 源码
  → tokenize.c
  → parse.c        语法、语义检查、AST
  → codegen.c      x86-64 机器码
  → pe.c           PE 头、节区、导入、重定位
  → .exe
```

- `src/flint.h`：token、类型、节点种类和硬限制。
- `src/tokenize.c`、`src/parse.c`、`src/slotmap.c`、`src/codegen.c`、`src/pe.c`、`src/debug.c`。
- `src/diag_ids.h` 与 `src/diag_help.h`：诊断码与 `--explain` 说明。
- `src/main.c`：命令行、include 展开和管线驱动。
- `src/stamp.c` 与 `src/stamp.h`：内嵌编译器来源和可选旁文件写入。

## 自举

`boot/` 是用 FLINT_CHAN 自己写的第二套实现：`b1_token.fl`、`b1_parse.fl`、`b1_emit.fl` 以及配套的 `lib_*.fl`。C 编译器和自举编译器按行为互相对账——编译、运行、比较——不要求逐字节相同。自举端的类型宇宙更窄；`boot\verify.ps1` 跑自举验证。

## 当前校验链

当前链由 `tools/` 下的原生 FLC 工具组成。它没有样本层，也不使用旧塔系统。

```text
版本戳检测
→ 函数声明扫描
→ 探针锁定目标
→ 结果
```

- **版本戳**：`stamp-check.exe` 检查产物内嵌 `.flcstmp` 与当前编译器是否一致。旁文件 `.stamp.json` 存在时，还会核对产物哈希和可选的源码列表。
- **函数声明扫描**：`function-scan.exe` 扫描 `src/` C 源码和 `lib/` FLC 标准库中的函数，在每个函数上方维护声明，检查缺失版本、缺失哈希、文本哈希漂移、缺失坐标和重复坐标。
- **探针**：`probe.exe` 按 `--all`、`--target`、`--coord` 或 `--function` 检查声明完整性，并逐个目标输出 `GREEN` 或 `RED`。
- **结果**：`validate.exe` 串联版本戳和探针，输出最终的 green/red。

`validate` 的 `--artifact` 是可选参数；不提供时版本戳步骤显示 unchecked，探针仍然运行。`--sources` 依赖 `hlc.exe -stamp-json` 生成的可选 `.stamp.json` 旁文件。

## 函数记录

每个函数声明紧贴定义上方：

```text
//@fn <函数版本> <文本哈希> #<坐标>
```

文本哈希覆盖函数签名和函数体，排除声明行。坐标在函数存活期间是永久的数字身份证。删除后的坐标进入空号池；缺坐标的函数取当前最小空号；同一时刻出现重复活坐标是错误。

`bitmap/bitmap.json` 是当前函数记录的投影。`logs/修改日志.jsonl` 是追加式日志，记录函数声明和版本戳的每个字段变化。源码与可执行检查是权威，文档只做索引。

## 原生链证明什么、不证明什么

原生链检查结构和来源属性：编译器哈希、声明存在性、文本哈希、坐标唯一性、探针选择、位图一致性和日志记录。它**不**证明行为等价或语义正确。行为由 `boot\verify.ps1` 和 `test/samples/` 下的样本覆盖；旧塔套件不在当前链上。

## 主要检查

| 检查 | 命令 | 期望 |
|---|---|---|
| 函数声明 | `tools\system-gate.exe scan` | `functions=... files=...` |
| 函数探针 | `tools\system-gate.exe probe --all` | `red=0` |
| 产物来源 | `tools\system-gate.exe validate --all --artifact <产物>` | `result green` |
| 位图同步 | `tools\system-gate.exe bitmap sync` | `bitmap sync ok` |
| 修改日志 | `tools\system-gate.exe log --kind function_decl --limit 20` | JSONL 记录 |
| 编译器版本 | `tools\compiler-version.exe` | `<sha256> : <版本>` |
| 自举 | `boot\verify.ps1` | 全绿，包括不动点 |

## 安全方向

方向是默认安全语义加显式 `unsafe`；不是完整借用检查器，也不使用 C++ 风格析构。进行中的工作包括不透明指针、带尺寸切片、`defer`、Arena 分配、`struct_pool` 代际句柄，以及除零、空指针和越界的自生成运行时陷阱。这些机制有的已部分实现，有的仍在计划中，不构成完成保证。
