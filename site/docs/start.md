# 快速上手

面向：会一点 C、没碰过 FLINT 的人。

## 环境

| 需要 | 说明 |
|---|---|
| Windows 10/11 x64 | 唯一目标平台 |
| MinGW-w64 `gcc` | 构建编译器本体用 |
| PowerShell 7 (`pwsh`) | 跑示例与门 |
| Node.js | `test\入口.mjs` 等工具需要 |

**所有命令都在仓库根目录执行**（`hlc.exe` 要能找到同级的 `lib\`）。

## 构建编译器

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

用 `cmd /c` 是因为 PowerShell 不会给原生程序展开通配符。构建完：

```powershell
.\hlc.exe
```

不给源文件时会打印用法并以非零退出，这是正常的。

## 第一个程序

新建 `hello.fl`：

```
int main() {
  print(["hello, flint\n"]);
  return 0;
}
```

```
.\hlc.exe hello.fl
.\hello.exe
```

`print([...])` 的方括号是**段列表**定界符，不是数组字面量。产物退出码 = `main` 的返回值。

## 编译命令

```
hlc [-t] [-safe] [-strict] [-o 输出.exe] [-run] <源文件> [源文件...]
hlc build <源文件>     编译到 build\<名>.exe
hlc run <源文件>       build 后立即运行
hlc --explain <诊断码>  解释一条诊断（原文案 + 为什么错 + 怎么改）
```

`-strict` 是严格诊断档：把几类静默问题（未初始化、宽度截断、常量下标越界、指针步进等）当作编译错误拦下。

## include 怎么找文件

`include "xxx.fl"` 的解析顺序（先近后远）：

1. 当前源文件所在目录
2. 编译器 `hlc.exe` 所在目录的 `lib\`

所以把 `hlc.exe` 挪走时，同目录要带上 `lib\`。

## 跑示例

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File examples\hello\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File examples\run-all.ps1
```

五个示例：hello / cn-print（中文打印）/ exitcode / filecount / window。每个目录都有 `build.ps1`。

## 跑门

```powershell
# 语言边界
powershell -NoProfile -ExecutionPolicy Bypass -File test\边界探针.ps1
# 双端一致（hlc vs boot）
powershell -NoProfile -ExecutionPolicy Bypass -File test\差分门.ps1
# 全塔（所有注册塔编译并运行，退出 42）
powershell -NoProfile -ExecutionPolicy Bypass -File test\tower-verify.ps1
# 位图一致性
pwsh -NoProfile -ExecutionPolicy Bypass -File test\位图.ps1
# FLGUI 回归
powershell -NoProfile -ExecutionPolicy Bypass -File test\flgui-verify.ps1
# 自举
powershell -NoProfile -ExecutionPolicy Bypass -File boot\verify.ps1
```

## 几个容易踩的坑

1. **`.fl` 源文件不要带 BOM**：带 BOM 的 UTF-8 会让词法器在第一行出错。
2. **中文文案别直接写进字符串字面量**：源码按 ASCII 处理，非 ASCII 文本参考 `examples\cn-print` 与 `lib\cn_lib.fl` 的做法。
3. **PowerShell 通配符**：`gcc src\*.c` 在 PowerShell 里不会被展开，用 `cmd /c "..."`。
4. **`hlc.exe` 与 `lib\` 的相对位置**：挪 exe 时最容易忘。
5. **没有 `argv`**：命令行参数要自己从 `GetCommandLineA()` 取（见 `examples\exitcode`、`examples\filecount`）。
