# Tools

The current validation tools are native FLC programs in `tools/`, compiled by `hlc.exe`. The compiler itself is the C code in `src/`. `system-gate.exe` is the public entry point and only dispatches to the other tools.

## System gate

Run from the repository root:

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe scan --fix
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe probe --target #00001
.\tools\system-gate.exe validate --all
.\tools\system-gate.exe validate --all --artifact <artifact>
.\tools\system-gate.exe validate --all --artifact <artifact> --sources
.\tools\system-gate.exe bitmap sync
.\tools\system-gate.exe bitmap list
.\tools\system-gate.exe bitmap show #00001
.\tools\system-gate.exe bitmap set #00001 zone core
.\tools\system-gate.exe log --kind function_decl --limit 20
.\tools\system-gate.exe stamp <artifact>
```

The native tools are:

| Tool | Function |
|---|---|
| `function-scan.exe` | Scan `src/` and `lib/`, check and optionally repair function declarations |
| `probe.exe` | Check declaration integrity for selected functions |
| `validate.exe` | Chain provenance and probe checks into a result |
| `stamp-check.exe` | Check the embedded `.flcstmp` section and optional sidecar |
| `compiler-version.exe` | Map the current `hlc.exe` hash to its version |
| `bitmap-edit.exe` | Sync, inspect, and edit bitmap fields |
| `log-query.exe` | Query the append-only modification log |
| `system-gate.exe` | Public command dispatcher |
| `fls_core.fl` | Shared native FLC core used by the tools |

## Compiler provenance stamp

Version stamping is on by default. `hlc.exe` embeds a read-only `.flcstmp` section in each compiled PE holding the SHA-256 of the compiler. No sidecar is written by default.

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe
```

`-stamp-json` explicitly adds `<output>.stamp.json` with the artifact hash, compiler hash, arguments, and source hashes. `-stamp` remains a compatibility switch.

```powershell
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` checks the embedded compiler hash against the current `hlc.exe`. If a sidecar exists, it also checks the artifact hash and source list. `--sources` requires a sidecar. Recorded paths are tried as-is first, then relative to the artifact directory.

`validate --artifact` is optional. Without it, the version-stamp step reports `unchecked` and the probe still runs. `--sources` without a sidecar is an error.

## Function declarations

Declarations use this form:

```text
//@fn <function version> <text hash> #<coord>
```

`function-scan.exe` scans all functions in `src/` C sources and `lib/` FLC sources. It checks missing declarations, missing versions, missing hashes, text-hash drift, missing coordinates, and duplicate coordinates. `scan --fix` writes repaired declarations and coordinates; the person or agent changing a function maintains its function version.

Coordinates are permanent while a function is alive. Deleted coordinates enter a free pool; missing coordinates take the smallest free ID; duplicate live coordinates are errors. History is preserved in the append-only log.

## Bitmap

`bitmap/bitmap.json` contains one node per function record: coordinate, file, name, version, text hash, zone, and an optional note. `bitmap-edit.exe sync` rebuilds nodes from source while preserving existing `zone` and `note` values.

```powershell
.\tools\bitmap-edit.exe sync
.\tools\bitmap-edit.exe show #00001
.\tools\bitmap-edit.exe set #00001 note "manual note"
```

## Modification log

`logs/修改日志.jsonl` is append-only. Each field change is one record with `time`, `kind`, `target`, `field`, `old`, and `new`. Kinds currently include `version_stamp` and `function_decl`.

```powershell
.\tools\system-gate.exe log --kind function_decl --limit 20
.\tools\system-gate.exe log --field text_hash --limit 20
.\tools\system-gate.exe log --since 2026-12-20T11:00:00
```

## Compiler version lookup

`tools\compiler-version.fl` embeds the known compiler hash-to-version map, one line per build:

```text
<sha256> : <major>_<YYYYMMDDHHMMSS>
```

Build and run it with the current compiler:

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

At runtime it hashes `hlc.exe` (current directory, its own directory, its parent, or the path supplied as the first argument), compares it with the compiler hash embedded in its own `.flcstmp` section, then looks up the version. A mismatch prints `self-old` and exits 1.
