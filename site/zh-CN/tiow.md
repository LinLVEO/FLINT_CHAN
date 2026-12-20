# 思考代替文字（TIOW）

TIOW 是一种方法：用可运行检查、坐标和位图取代行为描述文字，让判断不在文字里腐烂。本仓库有两套落地：`test/` 的旧塔式实现，以及 `tools/` 的原生 FLC 校验链。

方法论与一个三位 JavaScript 小演示在独立的 [TIOW 仓库](https://github.com/LinLVEO/tiow)。

## 原生 FLC 实现

`tools\system-gate.exe` 是原生链的入口：`scan`、`validate`、`probe`、`bitmap`、`log`、`stamp`。操作契约见 `skill\SKILL.md`。

## 内核

1. 一个位指名 `文件 + 函数`，不存行号，也不写描述。
2. 塔是一个普通可运行测试程序。对声明函数写的检查通过就点亮对应的位；所有声明的位都亮时，程序退出 `42`，否则退出码就是失败位的掩码。
3. 门审在临时副本里注入故障，要求对应的位变红。检查必须被证明能失败，才值得信任。
4. 位图是塔头的投影。它不保存行为描述；位图检查要求塔头一致且文字漂移为 0。

系统不知道、也不描述一个函数应该做什么。检查由作者（或 AI agent）写；系统只记录检查在哪里、现在通不通过。

## 失败模型

| 情况 | 结果 |
|---|---|
| 声明的检查全部通过 | `MASK` 全亮，退出 `42` |
| 被覆盖的源码行改变 | 对应的位熄灭；退出码就是掩码 |
| 目标函数缺失或重复 | `BITFIELD-INVALID bitN DEF-COUNT=...`，退出 `255` |
| 目标文件缺失 | `BITFIELD-INVALID bitN FILE-MISSING`，退出 `255` |
| 绑定失效 | 其他位仍继续给出结论，不早退 |

只要相关的源码一变，检查就该变红，这是故意的。思考代替文字不是变异测试或语义等价系统；维护简单来自“检查跟着源码一起改”这条纪律。

## 仓库里的文件

- `test\facts\*.fl` —— 塔与位头。
- `test\位图.json` —— 位图投影。
- `test\入口.mjs` —— 站 CLI：图、报、塔、潮、审。
- `test\门审.ps1` —— 在临时副本上做门审变异。
- `test\位图.ps1` —— 位图一致性检查。
- `test\tower-verify.ps1` —— 编译并运行所有注册塔，要求退出 `42`。
- `test\塔模板.fl` 与 `test\立塔.ps1` —— 塔模板与立塔工具。

## 命令

在仓库根目录运行：

```powershell
node test\入口.mjs overview
node test\入口.mjs map
node test\入口.mjs report f177#0
node test\入口.mjs tower f177_buf_le_writer
node test\入口.mjs tide --all
node test\入口.mjs gate f177_buf_le_writer
```

PowerShell 门也保留：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File test\tower-verify.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File test\位图.ps1
```

## 当前快照

本次更新时，`node test\入口.mjs overview` 报告：107 座注册塔、684 条塔头位域、3 条特殊条目。`node test\入口.mjs map` 报告 `VERDICT consistent`，且 `stale=0`、`mismatch=0`、`text-drift=0`。核心源码与 `lib/` 的覆盖缺口为 0；`project` 中不在必包范围的文件仍只作提示缺口。
