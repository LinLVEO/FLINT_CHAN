---
name: flint-system-gate
description: Entry point for the FLINT validation system. Start from the system gate and use the native FLC tools for version stamps, function declarations, coordinates, the bitmap, note fields, and the modification log.
---

# FLINT Validation System

Start from the system gate.

The system gate only dispatches commands; it carries no validation logic itself. All system tools are written in FLC and compiled by `hlc` into native executables.

[中文](SKILL.md) | English

## System gate

Run from the repository root:

```text
tools\system-gate.exe <command> [args...]
```

Common commands:

```text
tools\system-gate.exe scan
tools\system-gate.exe scan --fix
tools\system-gate.exe probe --all
tools\system-gate.exe probe --target #00001
tools\system-gate.exe validate --all
tools\system-gate.exe validate --all --artifact <stamped-artifact>
tools\system-gate.exe validate --all --artifact <stamped-artifact> --sources
tools\system-gate.exe validate --target #00001
tools\system-gate.exe bitmap sync
tools\system-gate.exe bitmap list
tools\system-gate.exe bitmap show #00001
tools\system-gate.exe bitmap set #00001 zone core
tools\system-gate.exe log --kind function_decl --limit 20
tools\system-gate.exe stamp <stamped-artifact>
```

The tools themselves can fail. A tool result is not the final authority. When the tooling looks wrong, go back to the source, the note fields, and the artifact to verify and make the final call. The model is the final reviewer.

## Version stamp

A version stamp belongs to a **file or compiled artifact**. It records the compiler that produced it, the compiler hash, and related artifact information, so provenance and version consistency can be checked. The version stamp and the function version are two independent version lines.

Version stamping is on by default and writes only the embedded `.flcstmp` section; no sidecar is written by default. Add `-stamp-json` to the compiler when a full provenance list is needed, producing `<artifact>.stamp.json`. `stamp-check --sources` depends on that sidecar.

The validation path checks the version stamp first. If it matches and the previous result is reliable, that step passes. If it differs or the artifact changed, the path continues into function declaration scanning and probe locking. `--artifact` sends an artifact to `tools\stamp-check.exe`; without it, the version-stamp step is skipped.

## Function declarations

A function declaration sits directly above the function definition:

```text
//@fn <function-version> <text-hash> #<coord>
```

Fields:

- **Function version** — the function's own version, maintained by whoever changes it.
- **Text hash** — the SHA-256 of the function signature and body, excluding the `//@fn` declaration line.
- **Coordinate** — the function's numeric identity, recorded by number.

Coordinate rules:

- A live function's coordinate never changes.
- After a function is deleted, its coordinate enters a free pool and may be reused by a new function.
- A function without a coordinate takes the smallest free number.
- At any moment one coordinate belongs to one live function; duplicate ownership is an error.
- Historical records remain in the log; the same coordinate may belong to different functions at different times.

The scanner covers every function in the repository's `src/` C sources and `lib/` FLINT sources. The tools scan, compute hashes, allocate missing coordinates, and write declarations back. The function version is maintained by the person or agent changing the function.

## Bitmap

The bitmap is the second layer of structure and takes over the role of the old tower system. Each bitmap node connects function coordinate, file, function name, version, text hash, zone, and related fields.

```text
bitmap-edit.exe sync
bitmap-edit.exe list
bitmap-edit.exe show <coord>
bitmap-edit.exe set <coord> zone|note <value>
```

`sync` rebuilds nodes from source and function declarations while preserving existing `zone` and `note` fields. `set` edits the manual fields of an individual node.

## Note field

The note field is the independent area renamed from the old "information station" and is written manually. Notes do not mix into function declarations, version stamps, or the modification log.

## Modification log

`logs/修改日志.jsonl` is an append-only log. It records every change to a version stamp or a function-declaration field, with a timestamp and category. Current categories:

- `version_stamp`
- `function_decl`

Each record contains `time`, `kind`, `target`, `field`, `old`, and `new`. Each field change is recorded separately; history is never overwritten.

Query examples:

```text
tools\system-gate.exe log --kind function_decl --target lib\actor.fl#actor_frame
tools\system-gate.exe log --field text_hash --limit 20
tools\system-gate.exe log --since 2026-12-20T11:00:00
```

## Validation path

```text
version-stamp check
→ function declaration scan
→ probe locks target
→ result
```

Supported selections:

- Batch: `--all`
- Specific target: `--target`, `--coord`, or `--function`

The probe is the separate tool `tools\probe.exe`; the validator is `tools\validate.exe`. There is no sample layer; the sample concept has been removed.
