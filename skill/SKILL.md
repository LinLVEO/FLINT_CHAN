---
name: flint-system-gate
description: FLINT 校验系统入口。走系统总门调用原生 FLC 工具；涉及版本戳、函数声明、坐标、位图、备注区和修改日志时按本 skill 处理。
---

# FLINT 校验系统

[English](SKILL.en.md) | 中文

走系统总门即可开始。

系统总门只负责调用工具，不承载校验业务逻辑。所有系统工具都由 FLC 编写并由 hlc 编译为原生 exe。

## 系统总门

在仓库根目录：

```text
tools\system-gate.exe <command> [args...]
```

常用命令：

```text
tools\system-gate.exe scan
tools\system-gate.exe scan --fix
tools\system-gate.exe probe --all
tools\system-gate.exe probe --target #00001
tools\system-gate.exe validate --all
tools\system-gate.exe validate --all --artifact <带戳产物>
tools\system-gate.exe validate --all --artifact <带戳产物> --sources
tools\system-gate.exe validate --target #00001
tools\system-gate.exe bitmap sync
tools\system-gate.exe bitmap list
tools\system-gate.exe bitmap show #00001
tools\system-gate.exe bitmap set #00001 zone core
tools\system-gate.exe log --kind function_decl --limit 20
tools\system-gate.exe stamp <带戳产物>
```

工具自身可能出错。工具结果不是最终权威；发现设施异常时，回到源码、备注区和产物核实并兜底。模型是最终审查者。

## 版本戳

版本戳属于**文件或编译产物**，记录它来自哪个编译器、编译器哈希以及相关产物信息，用于判断产物来源和版本是否一致。版本戳与函数版本是两条独立版本线。

版本戳默认开启，只写内嵌 `.flcstmp`，默认不写旁文件。需要完整来源清单时给编译器加 `-stamp-json`，生成 `<产物>.stamp.json`；`stamp-check --sources` 依赖该旁文件。

校验路径先检测版本戳；版本一致且旧结论可靠时可以通过，不一致或存在变化时再进入函数声明扫描和探针锁定。`--artifact` 把产物交给 `tools\stamp-check.exe` 校验；不传时版本戳步骤跳过。

## 函数声明

函数声明紧贴函数定义上方，格式为：

```text
//@fn <函数版本> <文本哈希> #<坐标>
```

含义：

- **函数版本**：函数自己的版本，由修改者声明
- **文本哈希**：函数签名与函数体文本的 SHA-256，计算时排除 `//@fn` 声明行
- **坐标**：函数的数字身份证，按编号记录

坐标规则：

- 活着的函数坐标永不变
- 函数删除后，其编号进入空号池，可由新函数补位
- 缺坐标的函数取当前最小空号
- 同一时刻一个坐标只能属于一个活函数；重复占用报错
- 历史日志保留，同一坐标在不同时间段可以属于不同函数

函数声明扫描范围是当前仓库 `src/` 的 C 源码与 `lib/` 的 FLINT 标准库全部函数。工具负责扫描、计算哈希、补坐标和写回声明；版本值由修改者维护。

## 位图

位图是第二层结构，承接原塔的功能；旧塔作为独立结构退场。位图节点关联函数坐标、文件、函数名、版本、文本哈希以及区域等字段。

```text
bitmap-edit.exe sync
bitmap-edit.exe list
bitmap-edit.exe show <coord>
bitmap-edit.exe set <coord> zone|note <value>
```

`sync` 从源码和函数声明重建节点，并保留已有的 `zone`、`note`。`set` 用于独立编辑节点的可手工字段。

## 备注区

备注区是原“信息站”改名后的独立区域，由人工书写。备注不混入函数声明、版本戳或修改日志。

## 修改日志

`logs/修改日志.jsonl` 是追加式日志，记录版本戳和函数声明任一参数的变动，带时间戳和类别。类别包括：

- `version_stamp`
- `function_decl`

每条记录包含 `time`、`kind`、`target`、`field`、`old`、`new`。每个字段的修改单独记录，不覆盖历史。

日志查询：

```text
tools\system-gate.exe log --kind function_decl --target lib\actor.fl#actor_frame
tools\system-gate.exe log --field text_hash --limit 20
tools\system-gate.exe log --since 2026-12-20T11:00:00
```

## 校验路径

```text
版本戳检测
→ 函数声明扫描
→ 探针锁定目标
→ 结果
```

校验支持：

- 批量：`--all`
- 指定：`--target`、`--coord` 或 `--function`

探针是独立工具 `tools\probe.exe`；校验器是 `tools\validate.exe`。没有样本层，样本概念已取消。
