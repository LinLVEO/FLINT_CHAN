# FLINT_CHAN — Exploring New Possibilities in the AI Era

**FLC (the FLINT_CHAN compiler): a self-contained Windows x64 toolchain — compiler, standard library, GUI library, and executable-assertion system — built without LLVM, an assembler, a linker, or a C runtime.**

English | [中文](README.zh-CN.md)

> **Current phase: AI agents only.** The human-facing IDE is not ready yet. Humans can use FLINT_CHAN once the IDE is complete.

FLINT_CHAN is an experimental programming language for Windows x64, exploring new possibilities in the AI era. The compiler turns FLINT_CHAN source directly into x86-64 machine code and writes the PE executable itself. The standard library is FLINT_CHAN source and is included directly; the GUI library draws its own controls; behavior is checked by executable assertions, not by comments.

## What is here

- **`hlc.exe`** — the prebuilt Windows x64 compiler, included in the repository root. Keep `lib\` next to it.
- **`src/`** — the original compiler in C: `tokenize → parse → codegen → PE`, in about a dozen files.
- **`boot/`** — a second compiler implementation written in FLINT_CHAN itself. The two implementations are checked against each other by the differential gate.
- **`lib/`** — the source-level standard library: strings, encoding, networking, HTTP, images, audio, game support, FLGUI.
- **`test/`** — the legacy tower-based TIOW implementation: towers, bit declarations, the bitmap, gate mutation audits, and the tide runner.
- **`tools/`** — the native FLC validation chain: function declarations, bitmap, modification log, version stamps, and `system-gate.exe`.
- **`apps/` and `games/`** — working FLINT_CHAN programs, including *MIST SEA*, a single-file demo with its own offline AVI recorder.
- **`site/`** — the bilingual project documentation site. It documents the project, not how to learn the language.

## Run the compiler

Windows x64 only. A compiler binary is already here:

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` finds the standard library in `lib\` beside the executable. If you move the compiler, move `lib\` with it.

To rebuild the compiler from source, use MinGW-w64 `gcc`:

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

Version stamping is on by default: the compiler embeds a read-only `.flcstmp` section holding the SHA-256 of `hlc.exe`. By default it writes no sidecar; `-stamp-json` explicitly writes `<output>.stamp.json` with the full provenance record (compiler hash, artifact hash, every source file read, and arguments). `-stamp` remains as a compatibility switch:

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# Optional: also write the sidecar and verify sources
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` is a native FLC checker: without a sidecar it verifies the embedded compiler hash against the current `hlc.exe`; when a sidecar exists it also verifies the artifact hash and source list, and `--sources` requires that sidecar. The stamp records provenance; correctness still comes from towers and gates.

Compiler version lookup is an FLC program at `tools\compiler-version.fl`, with known `<sha256> : <major>_<YYYYMMDDHHMMSS>` pairs embedded in its source. Compile it with the current compiler, then run:

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

It hashes `hlc.exe` in the current directory (or the path in argument 1) and compares it with the compiler hash embedded in its own `.flcstmp` section. A mismatch prints `self-old` and exits 1: the checker itself was built by an older compiler. Minor changes update only the timestamp suffix; the current version is `0.1_20261220213840`.

## TIOW: Thinking Instead of Words

TIOW is a method: keep behavior from rotting in prose by expressing verdicts through executable checks, coordinates, and bitmaps. This repository carries two implementations: the legacy tower system in `test/` and the native FLC validation chain in `tools/`. The entry point for the native chain is `tools\system-gate.exe`.

### Legacy tower implementation

- A bit names a `file + function`; it stores no line number and no description.
- A tower is an ordinary runnable test program. Passing checks set bits. All declared bits set exits `42`; otherwise the exit code is the bitmask of failing functions.
- Renaming a function or changing a covered line makes its bit go dark. A missing or duplicated target is reported as `BITFIELD-INVALID`.
- A gate audit injects failures into a temporary copy to prove a check can go red without touching the source or the tower.
- `test/位图.json` is a projection of the tower headers. The map check requires `VERDICT consistent` and zero text drift.

```powershell
node test\入口.mjs overview
node test\入口.mjs map
node test\入口.mjs tide --all
node test\入口.mjs gate f177_buf_le_writer
```

The methodology and a small three-bit JavaScript demo are in the separate [TIOW repository](https://github.com/LinLVEO/tiow).

## Status and limitations

FLINT_CHAN is an experiment, not a finished product.

- Windows x64 is the only target.
- There are no generics, no threads/concurrency, and no package manager. `module` / `import` v0 exists in both compiler implementations.
- The safety direction — default-safe semantics, explicit `unsafe`, slices, `defer`, generation handles — is in progress, not complete.
- **The human-facing IDE is not finished. In this phase FLINT_CHAN is used by AI agents; humans can use it once the IDE is complete. No human usage tutorials are provided yet.**
- The repository contains the executable checks. Documentation only indexes them.

## Repository map

| Path | What it is |
|---|---|
| `hlc.exe` | Prebuilt Windows x64 compiler |
| `src/` | Compiler core in C |
| `boot/` | Self-hosted compiler in FLINT_CHAN |
| `lib/` | Standard library and FLGUI |
| `test/` | Legacy TIOW tower implementation: towers, bitmap, gates, regression tests |
| `tools/` | Native FLC validation chain: declarations, bitmap, logs, version stamps |
| `apps/`, `games/` | FLINT_CHAN applications and games |
| `examples/` | Minimal FLINT_CHAN programs |
| `site/` | Bilingual documentation site source |
| `tools/` | Build and asset helpers |

## Documentation

<https://linlveo.github.io/FLINT_CHAN/>

The site covers the project overview, compiler architecture, and TIOW. API and language behavior are defined by the source and the executable checks in the repository.

## License

Source code: MIT (`LICENSE`). Documentation: CC BY 4.0.
