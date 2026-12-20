# 工具

当前校验工具是 `tools/` 下的原生 FLC 程序，由 `hlc.exe` 编译。编译器本体仍是 `src/` 的 C 代码。`system-gate.exe` 是公开入口，只负责把命令分发给其它工具。

## 系统总门

在仓库根目录运行：

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe scan --fix
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe probe --target #00001
.\tools\system-gate.exe validate --all
.\tools\system-gate.exe validate --all --artifact <产物>
.\tools\system-gate.exe validate --all --artifact <产物> --sources
.\tools\system-gate.exe bitmap sync
.\tools\system-gate.exe bitmap list
.\tools\system-gate.exe bitmap show #00001
.\tools\system-gate.exe bitmap set #00001 zone core
.\tools\system-gate.exe log --kind function_decl --limit 20
.\tools\system-gate.exe stamp <产物>
```

原生工具：

| 工具 | 作用 |
|---|---|
| `function-scan.exe` | 扫描 `src/` 和 `lib/`，检查并可选修复函数声明 |
| `probe.exe` | 按选择范围检查函数声明完整性 |
| `validate.exe` | 串联来源检查和探针检查，输出结果 |
| `stamp-check.exe` | 检查内嵌 `.flcstmp` 节和可选旁文件 |
| `compiler-version.exe` | 将当前 `hlc.exe` 哈希映射到版本 |
| `bitmap-edit.exe` | 同步、查看、编辑位图字段 |
| `log-query.exe` | 查询追加式修改日志 |
| `system-gate.exe` | 公开命令分发入口 |
| `fls_core.fl` | 工具共用的原生 FLC 核心 |

## 编译器来源戳

版本戳默认开启。`hlc.exe` 在每个编译产物内嵌只读 `.flcstmp` 节，记录编译器的 SHA-256。默认不写旁文件。

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe
```

`-stamp-json` 明确要求额外写 `<输出>.stamp.json`，记录产物哈希、编译器哈希、参数和源码哈希。`-stamp` 保留为兼容开关。

```powershell
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` 用当前 `hlc.exe` 核对内嵌编译器哈希。旁文件存在时，再核对产物哈希和源码清单。`--sources` 依赖旁文件。记录路径先按原样读取，再按产物所在目录解析相对路径。

`validate --artifact` 是可选参数。不提供时版本戳步骤显示 `unchecked`，探针仍然运行。`--sources` 在没有旁文件时是错误。

## 函数声明

声明格式：

```text
//@fn <函数版本> <文本哈希> #<坐标>
```

`function-scan.exe` 扫描 `src/` C 源码和 `lib/` FLC 源码中的全部函数，检查缺失声明、缺失版本、缺失哈希、文本哈希漂移、缺失坐标和重复坐标。`scan --fix` 写回修复后的声明和坐标；修改函数的人或 agent 维护函数版本。

坐标在函数存活期间永久不变。删除后的坐标进入空号池；缺坐标的函数取当前最小空号；同一时刻出现重复活坐标是错误。历史保留在追加式日志里。

## 位图

`bitmap/bitmap.json` 每个函数记录一个节点：坐标、文件、函数名、版本、文本哈希、区域和可选备注。`bitmap-edit.exe sync` 从源码重建节点，并保留已有的 `zone` 与 `note`。

```powershell
.\tools\bitmap-edit.exe sync
.\tools\bitmap-edit.exe show #00001
.\tools\bitmap-edit.exe set #00001 note "人工备注"
```

## 修改日志

`logs/修改日志.jsonl` 是追加式日志。每个字段变化一条记录，包含 `time`、`kind`、`target`、`field`、`old`、`new`。当前类别包括 `version_stamp` 和 `function_decl`。

```powershell
.\tools\system-gate.exe log --kind function_decl --limit 20
.\tools\system-gate.exe log --field text_hash --limit 20
.\tools\system-gate.exe log --since 2026-12-20T11:00:00
```

## 编译器版本查询

`tools\compiler-version.fl` 内嵌已知的编译器哈希到版本映射，每个构建一行：

```text
<sha256> : <大版本号>_<YYYYMMDDHHMMSS>
```

用当前编译器构建并运行：

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

运行时它计算 `hlc.exe` 的 SHA-256（当前目录、自身目录、父目录，或第一个参数指定路径），与自身 `.flcstmp` 节里记录的编译器哈希对比，再查版本。不一致会打印 `self-old` 并退出 1。
