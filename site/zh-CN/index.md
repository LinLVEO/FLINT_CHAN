---
layout: home
hero:
  name: FLINT_CHAN
  text: 面向 agent 全链路开发的 Windows x64 自包含工具链
  tagline: FLC 自己掌握编译器链、标准库、GUI 层和原生 FLC 校验工具。不借 LLVM、不借汇编器、不借链接器、不背 C 运行时。
  actions:
    - theme: brand
      text: 总览
      link: /zh-CN/overview
    - theme: alt
      text: 思考代替文字
      link: /zh-CN/tiow
    - theme: alt
      text: 语言看板
      link: /zh-CN/showcase
    - theme: alt
      text: ACS
      link: https://github.com/LinLVEO/ACS/blob/main/README.zh-CN.md
    - theme: alt
      text: GitHub
      link: https://github.com/LinLVEO/FLINT_CHAN
features:
  - title: 设计目标就是 agent
    details: IDE 是 agent 全链路开发环境。面向人类的 IDE 使用已被放弃，不是尚未完成的阶段。
  - title: 整条链自己掌握
    details: tokenize → parse → x86-64 机器码 → PE，不借 LLVM、汇编器、链接器，也不依赖 C 运行时。
  - title: TIOW 是方法
    details: Thinking Instead of Words 用可执行结构承载判断，减少对行为描述文字的依赖。仓库只是它的实现，不给实现另起名字。
  - title: 原生 FLC 校验链
    details: 函数声明、临时坐标、文本哈希、位图、追加式日志、探针和编译版本戳由 FLC 编写的工具维护。
  - title: 语言看板
    details: 跳一跳（JumpJoy）是一个用 FLINT_CHAN 写的可玩 Windows 游戏，用真实交互负载展示语言和标准库。
  - title: ACS —— AIagent 代码工作台
    details: 第一原型是 FLINT_CHAN/tools/ide 里的 FLC 原生 IDE；介绍、设计说明和演示图放在 ACS 仓库，中文介绍与英文介绍可互相切换。
---
