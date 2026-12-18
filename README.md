# FLINT · 打火石

**在 AI 时代探索新范式的语言。**

一门不借 LLVM、不借汇编器、不借链接器、不背 C 运行时的 Windows x64 语言：编译器自己产 x86-64 机器码、自己写 PE；标准库是纯源码；界面库自绘；行为由可执行的判据钉住。

> 定位是探索，不是宣言。下面每一句都能在仓库里找到代码或门去核对。

## 在探索什么

AI 开始写越来越多的代码以后，语言该长什么样？FLINT 想回答的几个问题：

- **机器写的代码，怎么被机器验证？** 行为写成可执行的判据（`test\` 下的塔、探针、门），不写在注释里，不靠人眼。
- **产物确定不确定？** 相同源码相同产物；自举两代对得上；每个门都能重跑出同样结果。
- **内核能不能被读完？** 编译器 `src\` 只有十来个 C 文件，不依赖外部代码生成器。读懂了整条链，才有资格改它。
- **危险摆没摆在明面上？** 指针、FFI、运行时检查放在明处；正在推进的方向是「默认安全 + 显式 unsafe」。

## 今天能做什么

- **编译器 `hlc`**：`tokenize → parse → codegen → pe` 全自产，产出单文件、零依赖的 exe
- **自举 `boot\`**：用本语言写的第二套实现，与 C 版 `hlc` 由差分门按行为对账
- **标准库 `lib\`**：源码级 `.fl` 库，`include` 即用；语言级 `module` / `import` / `名字::符号` 命名空间 v0 已在 C 版与自举版同时可用——字符串、编码、网络、HTTP、图像、音频、游戏、GUI……
- **FLGUI**：立即模式 GUI，窗口与控件全部自绘
- **迷雾海**：塔 / 位域 / 位图 / 门审，一套让改动可验证的断言系统；方法论与英文主稿见 [mistsea](https://github.com/LinLVEO/mistsea)

## 代表作：《雾海 · MIST SEA》

![MIST SEA](site/public/mistsea.png)

一个由 FLINT 编译出的单文件 Windows demo：约 180 KB（含内建 AVI 录制器）、零外部资源、不背 C 运行时，60 FPS。320×180 纯整数固定点软渲染后 3 倍放大到 960×540——红白/青白/金白条带灯塔、灯笼房与旋转光束、礁石底座和水面倒影、贴近海面分层漂移的海雾、程序化星空与极光、海面波光与落日反光、上升光点、流星；同时用 `waveOut` 输出程序合成的芯片音乐（方波贝斯 / 三角波琶音 / 正弦铺底 / 底鼓 / 噪声镲）。源码只有三个文件：`main.fl`（窗口、主循环、AVI 封装）、`scene.fl`（场景渲染）、`sound.fl`（音频合成）。

```powershell
.\hlc.exe apps\mistsea\main.fl -o apps\mistsea\mistsea.exe
.\apps\mistsea\mistsea.exe              # ESC 退出
.\apps\mistsea\mistsea.exe -shot out.bmp  # 离线出一帧
.\apps\mistsea\mistsea.exe -rec out.avi 240  # 离线渲染 240 帧带音轨 AVI
```

`-rec` 不依赖录屏或 ffmpeg：同一套渲染函数按 60 FPS 逐帧离线出图，FLC 自己写未压缩 DIB 视频 + 程序合成 PCM 音轨交错的 AVI（RIFF/`movi`/`idx1` 全由 FLINT 代码拼出）。

场景模块 `scene.fl` 在 C 版 `hlc` 与自举版 `boot\b1_emit.exe` 下编译出的帧校验和一致（`probe.fl` 返回 108）；`sound.fl` 用了 `int_64` 音频句柄，只由真 flint 端编译。

## 迷雾海 · Mistsea

迷雾海的方法论与英文主稿独立维护：[LinLVEO/mistsea](https://github.com/LinLVEO/mistsea)（[中文镜像](https://github.com/LinLVEO/mistsea/blob/main/README.zh-CN.md)）。本仓库是它的第一份实装。

- 断言绑定到函数名（`file + function`），不存行号、不写行为描述；
- 塔是可运行样本：全部声明的位通过退出 42，否则用掩码指出失败的位；
- 真实实例：[test/facts/f177_buf_le_writer.fl](test/facts/f177_buf_le_writer.fl) 与 [test/tower-verify.ps1](test/tower-verify.ps1)。

## 还没做

- 只有 Windows x64；没有跨平台
- 没有泛型、没有并发（线程）
- 包管理还没有；模块系统 v0 已有（`module` 声明 + `import` 展开 + `名字::符号` 限定访问，C 版 hlc 与自举版 boot 行为一致）
- 安全系统正在落地：默认安全、胖切片、`defer`、代际句柄……

## 快速开始

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"     # 构建编译器
.\hlc.exe examples\hello\hello.fl       # 编译 -> examples\hello\hello.exe
.\examples\hello\hello.exe              # 运行
```

更多见文档站的「快速上手」。

## 仓库地图

| 路径 | 是什么 |
|---|---|
| `src\` | 编译器本体（C） |
| `boot\` | 自举端（用 FLINT 写） |
| `lib\` | 标准库与库（`.fl` 源码） |
| `apps\` / `games\` | 能跑的应用 / 游戏 |
| `examples\` | 最小示例（hello 等） |
| `test\` | 塔、探针、位图、门 |
| `site\` | 文档站源文件（VitePress） |

## 文档站

👉 <https://linlveo.github.io/FLINT_CHAN/>

索引、闲话与技术文档都在里面。

## 许可

源码 MIT（`LICENSE`）；文档 CC BY 4.0。
