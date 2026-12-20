---
layout: home
hero:
  name: FLINT_CHAN
  text: 一门探索 AI 时代新可能的 Windows x64 语言
  tagline: FLC 是自包含的编译器、标准库、GUI 库与可执行断言系统。不借 LLVM、不借汇编器、不借链接器、不背 C 运行时。
  actions:
    - theme: brand
      text: 总览
      link: /zh-CN/overview
    - theme: alt
      text: 思考代替文字
      link: /zh-CN/tiow
    - theme: alt
      text: GitHub
      link: https://github.com/LinLVEO/FLINT_CHAN
features:
  - title: 当前阶段：只开放给 AI agent
    details: 面向人类的 IDE 尚未完成；等 IDE 做完后，人类即可使用 FLINT_CHAN。
  - title: 仓库自带编译器成品
    details: hlc.exe 就在仓库根目录，源码级标准库在 lib/。
  - title: 整条链都是自己的
    details: tokenize → parse → x86-64 机器码 → PE，不借 LLVM、汇编器、链接器或 C 运行时。
  - title: 可执行断言
    details: 思考代替文字的塔式实现把位绑定到文件 + 函数；行为漂移时对应的位变红，并由门审变异证明它确实能抓错。
---
