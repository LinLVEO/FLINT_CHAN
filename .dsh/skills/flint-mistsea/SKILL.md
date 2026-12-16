---
name: flint-mistsea
description: 在 FLINT 仓库里用迷雾海（塔、位域、位图、门审）做开发、验证或查覆盖时用。用户说“迷雾海”“立塔”“查塔”“位图”“门审”“塔样本”“腐烂风险”“继续FL”“改编译器”时触发。
whenToUse: 改 FLINT 源码、加塔、查函数覆盖、跑塔/位图/门审、做迷雾海回归时
---

# FLINT 迷雾海

在仓库根目录运行全部命令。Windows、PowerShell 7、Node、MinGW gcc。

## 第一原则

- 真值源是源码、塔样本和门；说明文字不是真值。
- 不新增 `.md`、行为说明注释、位图 `does` 文案；行为用塔样本或测试表达。
- 塔头只记录文件与函数名，不记录行号；工具现场扫描定位。

## 先构建

```powershell
gcc -O2 src\*.c -o hlc.exe
.\hlc.exe boot\b1_emit.fl -o boot\b1_emit.exe
New-Item -ItemType Directory -Force tmp | Out-Null
```

## 入口

```powershell
node test\入口.mjs 迷雾海
node test\入口.mjs find --file lib\map_lib.fl
node test\入口.mjs find --fn map_hash
node test\入口.mjs find --kw map
node test\入口.mjs show f242#0
node test\入口.mjs check --file lib\map_lib.fl
```

## 塔与位图

- 塔位于 `test\facts`，头格式为 `// bitN <file> <function>`；样本全亮退出 `42`。
- 模板 `test\塔模板.fl`；立塔工具 `test\立塔.ps1`。
- 位图 `test\位图.json` 是唯一索引；条目 `does` 必须等于 `name`。
- 位图门 `test\位图.ps1` 必须 `VERDICT consistent`，且 `文字漂移` 为 0。
- 门审 `test\门审.ps1 -Tower <tower>`：检查头、编译、基线、位域名失效、文件失效、不早退、零残留。
- `test\门审.ps1` 只在临时塔副本上注入故障，不改源码或塔原件；门审进行中不要改源码。

## 改受覆盖函数

1. 改源码并同步塔样本。
2. `powershell -File test\位图.ps1 -Report`
3. `powershell -File test\门审.ps1 -Tower <tower>`
4. `powershell -File test\位图.ps1`，确认 `VERDICT consistent`。

## 常用门

```powershell
powershell -File test\tower-verify.ps1
node test\run-tests.js
powershell -File test\flgui-verify.ps1
```

- `test\tower-verify.ps1` 编译并运行全部注册塔，要求每个退出 `42`。
- 改 `lib\flgui*.fl` 时新增 `test\samples\flguiNN.fl` 与基线；老基线不改。

## boot 与双端

- boot 是另一份实现；缺什么去 `boot\lib_parse.fl` 读，类型宇宙以实际源码为准。
- 加语义前先量 `tools\boot余量.ps1`。
- 新语义用 `test\run-tests.js`、`test\差分门.ps1` 或新塔样本钉住。

## 目录

- `src\` 编译器；`lib\` 标准库与 FLGUI；`boot\` 自举端。
- `apps\`、`games\` 应用；project 区不立塔。
- `test\` facts、samples、门脚本、`入口.mjs`、`位图.json`、模板与全塔门。
- 本仓库不保留旧文档目录；此 skill 是迷雾海工作流的入口说明。
