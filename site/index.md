---
layout: home
hero:
  name: FLINT · 打火石
  text: 在 AI 时代探索新范式的语言
  tagline: 自己产 x86-64 机器码、自己写 PE 的 Windows x64 编译器；源码级标准库；自绘 GUI；行为由可执行判据钉住。
  actions:
    - theme: brand
      text: 进入索引
      link: /index/overview
    - theme: alt
      text: 闲话
      link: /notes/ai-era
    - theme: alt
      text: 迷雾海
      link: https://github.com/LinLVEO/mistsea
    - theme: alt
      text: GitHub
      link: https://github.com/LinLVEO/FLINT_CHAN
features:
  - title: 整条链都是自己的
    details: tokenize → parse → codegen → pe 全自产，不借 LLVM / 汇编器 / 链接器 / C 运行时。产物是单文件、零依赖的 exe。
  - title: 两套实现，按行为对账
    details: C 写的 hlc 与用 FLINT 写的 boot 自举端并存；差分门按行为比对，不靠文件相同。
  - title: 判据就是文档
    details: 塔、探针、位图、门审——行为写在可执行断言里，而不是注释里。
  - title: 正在做的安全路线
    details: 默认安全 + 显式 unsafe、不透明指针、胖切片、defer、Arena 与代际句柄、自产机器码插陷阱。
---
