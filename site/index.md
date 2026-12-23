---
layout: home
hero:
  name: FLINT_CHAN
  text: A self-contained Windows x64 toolchain for agent-driven development
  tagline: FLC owns the compiler chain, standard library, GUI layer, and native FLC validation tools. No LLVM, no assembler, no linker, no C runtime.
  actions:
    - theme: brand
      text: Overview
      link: /overview
    - theme: alt
      text: TIOW
      link: /tiow
    - theme: alt
      text: Language showcase
      link: /showcase
    - theme: alt
      text: ACS
      link: https://github.com/LinLVEO/ACS
    - theme: alt
      text: GitHub
      link: https://github.com/LinLVEO/FLINT_CHAN
features:
  - title: Agent-native by design
    details: The IDE is an agent full-chain development environment. Human-facing IDE use is deliberately excluded; this is not a temporary phase.
  - title: The whole chain is owned
    details: tokenize → parse → x86-64 machine code → PE, without LLVM, an assembler, a linker, or a C runtime.
  - title: TIOW is the method
    details: Thinking Instead of Words is a way to carry judgements through executable structure instead of prose. The repository implements it; the implementation has no separate name.
  - title: Native FLC validation
    details: Function declarations, temporary coordinates, text hashes, a bitmap, an append-only log, probes, and compiler version stamps are handled by tools written in FLC.
  - title: Language showcase
    details: JumpJoy is a playable Windows game written in FLINT_CHAN. It exercises the language and libraries on a real interactive workload.
  - title: ACS — AIagent Code Workbench
    details: The first prototype is the FLC Native IDE in FLINT_CHAN/tools/ide. Introduction, design notes, and demo stills live in the ACS repository.
---
