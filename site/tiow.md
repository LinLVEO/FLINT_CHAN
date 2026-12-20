# TIOW — Thinking Instead of Words

TIOW is a **method**: carry judgements through executable structure instead of prose. The repository is an implementation of the method; the implementation does not get a separate name.

The point is not to remove all writing. Prose still explains intent and scope. The point is to stop treating prose as the authority for behavior. When a conclusion can be checked by tooling, the tool result should be the evidence.

## What the current implementation does

The active implementation is the native FLC chain in `tools/`. It runs without a sample layer and does not depend on a tower system.

```text
compiler provenance
→ function declarations
→ probes
→ result
```

### Function declarations

A declaration sits directly above each function in `src/` C sources and `lib/` FLC sources:

```text
//@fn <function version> <text hash> #<coord>
```

- **Function version** is maintained by the person or agent changing the function.
- **Text hash** is the SHA-256 of the function signature and body, excluding the declaration line.
- **Coordinate** is a permanent numeric ID for a live function.
- A deleted coordinate enters a free pool. A missing coordinate takes the smallest free ID.
- Two live functions cannot share a coordinate.

`function-scan.exe` finds missing declarations, missing versions, missing hashes, text-hash drift, missing coordinates, and duplicate coordinates.

### Bitmap

`bitmap/bitmap.json` is a projection of the current function records. `bitmap-edit.exe sync` rebuilds it from source and declarations while preserving existing `zone` and `note` fields. The bitmap is a navigable index, not a behavior description.

### Modification log

`logs/修改日志.jsonl` is append-only. Each record has `time`, `kind`, `target`, `field`, `old`, and `new`. Every changed field gets its own record. `log-query.exe` filters by file, kind, target, field, or time.

### Compiler provenance

Every compiled artifact embeds a read-only `.flcstmp` section holding the SHA-256 of the `hlc.exe` that built it. The default build writes no sidecar. `-stamp-json` explicitly writes `<output>.stamp.json` with the artifact hash, compiler hash, arguments, and source list. `stamp-check.exe` verifies the embedded section against the current compiler; when the sidecar exists it also verifies the artifact hash and, with `--sources`, the recorded source files.

## Scope

The current native chain checks **structure and provenance**: declaration presence, text hashes, coordinates, probe selection, bitmap consistency, log records, and compiler identity. It does not prove semantic or behavioral correctness. Behavioral coverage is provided by `boot\verify.ps1` and `test/samples/`.

The method is separate from a particular implementation. The old tower-based system was an earlier implementation; it is not part of the current chain and is not required by these tools.

## Entry point

From the repository root:

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe validate --all --artifact <artifact>
```

See [Tools](./tools.md) for the full command set.
