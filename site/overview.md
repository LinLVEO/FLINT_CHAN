# Overview

> **Agent-native environment.** The IDE is an agent full-chain development environment. Human-facing IDE use is deliberately excluded; no human IDE path is planned.

FLINT_CHAN is an experimental Windows x64 programming language and toolchain built from scratch. Its compiler, `hlc`, generates x86-64 machine code and writes PE executables directly. The standard library is FLINT_CHAN source, the GUI layer is self-contained, and the current validation chain is implemented in FLC.

## What is in the repository

| Path | What it is |
|---|---|
| `hlc.exe` | Prebuilt Windows x64 compiler. Keep it with `lib\` beside it. |
| `src/` | Compiler core in C: tokenize → parse → codegen → PE. |
| `boot/` | A second compiler implementation written in FLINT_CHAN itself. |
| `lib/` | Source-level standard library and FLGUI. |
| `tools/` | Native FLC validation chain: function declarations, probes, bitmap, logs, and version stamps. |
| `tools/ide/` | FLC Native IDE, first prototype of [ACS](https://github.com/LinLVEO/ACS). |
| `bitmap/` | Current function bitmap projection. |
| `logs/` | Append-only modification log. |
| `skill/` | Operating contract for the validation system. |
| `apps/jumpjoy/` | JumpJoy, the language showcase game. |
| `test/samples/` | Regression samples used by `boot\verify.ps1`. |
| `examples/` | Minimal FLINT_CHAN programs. |
| `site/` | This bilingual documentation site. |

## Run the included compiler

Only Windows x64 is supported. The prebuilt compiler is already in the repository root:

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` finds `lib\` beside itself. If you move the executable, move `lib\` too. Rebuilding from source requires MinGW-w64 `gcc`:

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

## Current validation

The active chain is the native FLC toolchain in `tools/`. It verifies compiler version provenance, function declarations and coordinates, source text hashes, probe selection, the bitmap, and the append-only log. It has no sample layer and does not depend on the old tower system.

Run the public entry point from the repository root:

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe validate --all
```

`validate --artifact <file>` adds compiler-provenance checking for a stamped artifact. The artifact is optional; without it, the version-stamp step is reported as unchecked and the probe still runs. `--sources` requires the artifact's optional `.stamp.json` sidecar.

## Status and limitations

- Windows x64 is the only target.
- No generics, no threads/concurrency, no package manager; `module` / `import` v0 exists.
- Safety work — default-safe semantics, explicit `unsafe`, slices, `defer`, generation handles — is in progress, not complete.
- The human-facing IDE is deliberately not part of the plan. AI agents are the intended users.
- The current native chain checks structure and provenance. It does not prove behavioral equivalence; semantic checks remain in tests and boot verification.

## Documentation scope

This site covers the project overview, compiler architecture, TIOW, native tools, and the JumpJoy showcase. The FLC Native IDE prototype is indexed here; the introduction and design notes for [AIagent Code Workbench (ACS)](https://github.com/LinLVEO/ACS) live in the separate ACS repository. The site does not include a human language tutorial.
