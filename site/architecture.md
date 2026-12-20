# Compiler and validation

## Pipeline

`src/` is the original compiler, written in C. It does not use LLVM, an assembler, a linker, or a C runtime.

```text
FLINT_CHAN source
  → tokenize.c
  → parse.c        syntax, semantic checks, AST
  → codegen.c      x86-64 machine code
  → pe.c           PE headers, sections, imports, relocations
  → .exe
```

- `src/flint.h`: token, type, and node kinds, plus hard limits.
- `src/tokenize.c`, `src/parse.c`, `src/slotmap.c`, `src/codegen.c`, `src/pe.c`, `src/debug.c`.
- `src/diag_ids.h` and `src/diag_help.h`: diagnostic codes and `--explain` help.
- `src/main.c`: command line, include expansion, and pipeline driver.
- `src/stamp.c` and `src/stamp.h`: embedded compiler provenance and the optional sidecar writer.

## Self-hosting

`boot/` is a second implementation written in FLINT_CHAN itself: `b1_token.fl`, `b1_parse.fl`, `b1_emit.fl`, and supporting `lib_*.fl` files. The C compiler and the self-hosted compiler are checked against each other by behavior — compile, run, compare — not by byte equality. The boot side has a narrower type universe; `boot\verify.ps1` runs the bootstrap verification.

## Current validation chain

The current chain is implemented in native FLC under `tools/`. It has no sample layer and does not use the old tower system.

```text
版本戳检测
→ 函数声明扫描
→ 探针锁定目标
→ 结果
```

- **Version stamp** — `stamp-check.exe` verifies an artifact's embedded `.flcstmp` against the current compiler. When a `.stamp.json` sidecar exists, it also verifies the artifact hash and optional source list.
- **Function declaration scan** — `function-scan.exe` scans functions in `src/` C sources and `lib/` FLC sources. It records a declaration above each function and checks missing versions, missing hashes, text-hash drift, missing coordinates, and duplicate coordinates.
- **Probe** — `probe.exe` checks declaration integrity for `--all`, `--target`, `--coord`, or `--function`, and reports `GREEN` or `RED` per target.
- **Result** — `validate.exe` chains the stamp step and probe; it reports a final green/red result.

`validate`'s `--artifact` argument is optional. Without it, the stamp step is reported as unchecked and the probe still runs. The `--sources` option depends on the optional `.stamp.json` sidecar written by `hlc.exe -stamp-json`.

## Function records

Each function declaration sits directly above its definition:

```text
//@fn <function version> <text hash> #<coord>
```

The text hash covers the function signature and body, excluding the declaration line. A coordinate is a permanent numeric ID while the function is alive. Deleted coordinates enter a free pool; a function without a coordinate takes the smallest free ID; duplicate live coordinates are an error.

`bitmap/bitmap.json` projects the current function records. `logs/修改日志.jsonl` is append-only and records each declaration or stamp field change. The source and the executable checks are the authority; the docs are an index.

## What the native chain does and does not prove

The native chain checks structural and provenance properties: compiler hash, declaration presence, text hash, coordinate uniqueness, probe selection, bitmap consistency, and log records. It does **not** prove behavioral equivalence or semantic correctness. Behavior is covered by `boot\verify.ps1` and the samples under `test/samples/`; the old tower suite is not part of the current chain.

## Main checks

| Check | Command | Expected result |
|---|---|---|
| Function declarations | `tools\system-gate.exe scan` | `functions=... files=...` |
| Function probes | `tools\system-gate.exe probe --all` | `red=0` |
| Artifact provenance | `tools\system-gate.exe validate --all --artifact <artifact>` | `result green` |
| Bitmap sync | `tools\system-gate.exe bitmap sync` | `bitmap sync ok` |
| Modification log | `tools\system-gate.exe log --kind function_decl --limit 20` | JSONL records |
| Compiler version | `tools\compiler-version.exe` | `<sha256> : <version>` |
| Bootstrap | `boot\verify.ps1` | Passes, including the fixed point |

## Safety direction

The direction is default-safe semantics with explicit `unsafe`; it is not a full borrow checker and does not use C++-style destructors. Work in progress includes opaque pointers, sized slices, `defer`, Arena allocation, `struct_pool` generation handles, and self-generated runtime traps for division by zero, null pointers, and bounds errors. These mechanisms are planned or partial, not finished guarantees.
