# Compiler and verification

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

## Self-hosting

`boot/` is a second implementation written in FLINT_CHAN itself: `b1_token.fl`, `b1_parse.fl`, `b1_emit.fl`, and the supporting `lib_*.fl` files. The C compiler and the self-hosted compiler are checked against each other by the differential gate by behavior — compile, run, compare — not by byte equality.

The boot side has a narrower type universe than the full compiler. Known differences are tracked by the differential gate, and `boot/verify.ps1` runs the bootstrap verification.

## TIOW

TIOW is the method used to verify the compiler and libraries through executable evidence. The legacy tower implementation lives in `test/`; the native FLC validation chain lives in `tools/`; see [TIOW assertions](./tiow.md) for both entry points.

## Main checks

| Check | Command | Expected result |
|---|---|---|
| Bitmap consistency | `node test\入口.mjs map` | `VERDICT consistent`, zero text drift |
| All towers | `node test\入口.mjs tide --all` | All registered towers exit 42 |
| Gate audit | `node test\入口.mjs gate <tower>` | `GATE-SUMMARY` passes |
| Language boundary | `test\边界探针.ps1` | Valid probes compile; wall probes fail; gaps are zero |
| Differential gate | `test\差分门.ps1` | No new divergence between the two compilers |
| Bootstrap | `boot\verify.ps1` | Passes, including the fixed point |
| FLGUI regression | `test\flgui-verify.ps1` | Passes |

## Safety direction

The direction is default-safe semantics with explicit `unsafe`; it is not a full borrow checker and does not use C++-style destructors. Work in progress includes opaque pointers, sized slices, `defer`, Arena allocation, `struct_pool` generation handles, and self-generated runtime traps for division by zero, null pointers, and bounds errors.

These mechanisms are planned or partial, not finished guarantees.
