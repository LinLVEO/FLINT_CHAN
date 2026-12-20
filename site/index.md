---
layout: home
hero:
  name: FLINT_CHAN
  text: A Windows x64 language exploring new possibilities in the AI era
  tagline: FLC is a self-contained compiler, standard library, GUI library, and executable-assertion system. No LLVM, no assembler, no linker, no C runtime.
  actions:
    - theme: brand
      text: Overview
      link: /overview
    - theme: alt
      text: TIOW
      link: /tiow
    - theme: alt
      text: GitHub
      link: https://github.com/LinLVEO/FLINT_CHAN
features:
  - title: Current phase — AI agents only
    details: The human-facing IDE is not finished yet. Humans can use FLINT_CHAN once the IDE is complete.
  - title: Compiler binary included
    details: hlc.exe ships in the repository root, with the source-level standard library in lib/.
  - title: Whole chain is owned
    details: tokenize → parse → x86-64 machine code → PE, without LLVM, an assembler, a linker, or a C runtime.
  - title: Executable assertions
    details: TIOW's tower implementation binds bits to file + function, turns red when behavior drifts, and is checked by gate mutation audits.
---
