# TIOW — Thinking Instead of Words

TIOW is a method: keep behavior from rotting in prose by expressing verdicts through executable checks, coordinates, and bitmaps. This repository carries two implementations: the legacy tower system in `test/` and the native FLC validation chain in `tools/`.

The methodology and a small three-bit JavaScript demo are in the separate [TIOW repository](https://github.com/LinLVEO/tiow).

## Native FLC implementation

`tools\system-gate.exe` is the entry point for the native chain: `scan`, `validate`, `probe`, `bitmap`, `log`, and `stamp`. The operating contract is in `skill\SKILL.md`.

## The kernel

1. A bit names a `file + function`, never a line number or prose.
2. A tower is an ordinary runnable test program. Checks for the declared functions set bits. When every declared bit is set, the program exits `42`; otherwise the exit code is the bitmask of failing bits.
3. A gate audit injects failures into a temporary copy and requires the matching bit to go red. A check is trusted only after it has been shown it can fail.
4. The bitmap is a projection of tower headers. It stores no behavior descriptions; the map check requires consistent headers and zero text drift.

The system does not describe what a function is supposed to do. The check is written by the author (or an AI agent); the system records where it is and whether it passes now.

## Failure model

| Condition | Result |
|---|---|
| All declared checks pass | `MASK` with every bit set, exit `42` |
| A covered source line changes | The corresponding bit stays dark; exit code is the mask |
| A target function is missing or duplicated | `BITFIELD-INVALID bitN DEF-COUNT=...`, exit `255` |
| A target file is missing | `BITFIELD-INVALID bitN FILE-MISSING`, exit `255` |
| A binding is invalid | Other bits still report their conclusions; the tower does not exit early |

Making a check red on any relevant source change is intentional. TIOW is not a mutation-testing or semantic-equivalence system; maintenance is kept simple by requiring the check and the source to move together.

## Files in this repository

- `test\facts\*.fl` — towers and bit headers.
- `test\位图.json` — the bitmap projection.
- `test\入口.mjs` — the station CLI: map, report, tower, tide, gate.
- `test\门审.ps1` — gate mutation audit on a temporary copy.
- `test\位图.ps1` — bitmap consistency check.
- `test\tower-verify.ps1` — build and run every registered tower, requiring exit `42`.
- `test\塔模板.fl` and `test\立塔.ps1` — tower template and creation tool.

## Commands

Run from the repository root:

```powershell
node test\入口.mjs overview
node test\入口.mjs map
node test\入口.mjs report f177#0
node test\入口.mjs tower f177_buf_le_writer
node test\入口.mjs tide --all
node test\入口.mjs gate f177_buf_le_writer
```

The PowerShell gates are also available:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File test\tower-verify.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File test\位图.ps1
```

## Current snapshot

At the time of this update, `node test\入口.mjs overview` reports 107 registered towers, 684 head bit entries, and 3 special entries. `node test\入口.mjs map` reports `VERDICT consistent` with `stale=0`, `mismatch=0`, and `text-drift=0`. Core source and `lib/` coverage gaps are zero; `project` files outside the mandatory scope remain informational gaps.
