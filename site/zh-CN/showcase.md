# 语言看板：跳一跳

跳一跳（JumpJoy）是一个用 FLINT_CHAN 写的可玩 Windows 游戏。它是语言看板：一个完整的交互程序，不是语法演示。

源码：[`apps/jumpjoy/`](https://github.com/LinLVEO/FLINT_CHAN/tree/main/apps/jumpjoy)

## 它覆盖了什么

- Win32 窗口，480×270 软件帧缓冲缩放到窗口
- 鼠标和键盘输入
- 由 Windows 性能计数器驱动的固定步长游戏循环
- 程序化绘制：形状、渐变、文字、面板、特效
- 分数、最高分、金币、商店道具和成就
- 存档与读档
- 内置逻辑探针（`-probe`）和 smoke 模式（`-smoke`）

游戏由四个 FLC 源文件组成：

```text
apps/jumpjoy/
  core.fl    Win32 窗口、帧缓冲、绘制原语、输入、计时器、存档格式
  game.fl    游戏状态、跳跃逻辑、金币、商店、成就、存档读写
  draw.fl    游戏绘制与界面
  main.fl    入口、探针模式、smoke/shot 模式和游戏循环
```

## 构建与运行

在仓库根目录：

```powershell
.\hlc.exe apps\jumpjoy\main.fl -o apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe
```

运行内置逻辑检查：

```powershell
.\apps\jumpjoy\jumpjoy.exe -probe
```

`-probe` 不进入正常游戏循环，只运行游戏逻辑检查；全通过时退出码为 `42`。

## 为什么用它作看板

跳一跳把一个真实负载压在语言上：源码级标准库、GUI 与图形辅助、状态、输入、计时、持久化和 Windows 互操作必须一起工作。语言一旦变化，这个游戏是最早能看出代价的地方之一。
