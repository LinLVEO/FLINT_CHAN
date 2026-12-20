# Overview

> **Current phase: AI agents only.** The human-facing IDE is not ready yet. Humans can use FLINT_CHAN once the IDE is complete.

FLINT_CHAN is an experimental Windows x64 programming language and compiler toolchain built from scratch, exploring new possibilities in the AI era. Its compiler, `hlc`, generates x86-64 machine code and writes PE executables directly. The standard library is FLINT_CHAN source, the GUI library is self-drawn, and behavior is verified by executable assertions.

## What is in the repository

| Path | What it is |
|---|---|
| `hlc.exe` | Prebuilt Windows x64 compiler. Keep it with `lib\` beside it. |
| `src/` | Compiler core in C: tokenize → parse → codegen → PE. |
| `boot/` | A second compiler implementation written in FLINT_CHAN itself. |
| `lib/` | Source-level standard library and FLGUI. |
| `test/` | Legacy TIOW tower implementation: towers, bitmap, gate audits, regression tests. |
| `tools/` | Native FLC validation chain: declarations, bitmap, logs, stamps. |
| `tools/` | Provenance and compiler-version checks, including the embedded `.flcstmp` stamp tools. |
| `apps/`, `games/` | Working FLINT_CHAN programs, including the *MIST SEA* demo. |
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

## Status and limitations

- Windows x64 is the only target.
- No generics, no threads/concurrency, no package manager; `module` / `import` v0 exists.
- Safety work — default-safe semantics, explicit `unsafe`, slices, `defer`, generation handles — is in progress, not complete.
- **The human-facing IDE is not finished. In this phase FLINT_CHAN is used by AI agents; humans can use it once the IDE is complete. No human usage tutorials are provided yet.**
- The executable checks in `test/` are the source of truth; the documentation only indexes them.

## Documentation scope

This site covers the project overview, compiler architecture, and TIOW. It intentionally does not include a language tutorial while FLINT_CHAN is in the AI-agent phase.
