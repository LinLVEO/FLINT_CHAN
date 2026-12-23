# FLINT_CHAN — a self-contained toolchain for agent-driven development

**FLC (FLINT_CHAN compiler): a self-contained Windows x64 toolchain — compiler, standard library, GUI library, and native FLC validation — without LLVM, an assembler, a linker, or a C runtime.**

[中文](README.zh-CN.md) | English

> **Current phase: agent-native.** The IDE is an agent full-chain development environment. Human-facing IDE use is deliberately excluded; this is not a temporary phase.

FLINT_CHAN is an experimental Windows x64 programming language. Its compiler turns FLC source directly into x86-64 machine code and writes PE executables. The standard library is FLC source; the GUI layer is self-contained; the current validation chain is implemented in FLC.

## What is in the repository

- **`hlc.exe`** — the prebuilt Windows x64 compiler, included in the repository root. Keep `lib\` next to it.
- **`src/`** — the C compiler: `tokenize → parse → codegen → PE`, plus diagnostics and version-stamp support.
- **`boot/`** — a second compiler implementation written in FLINT_CHAN itself. The two implementations are checked against each other by the differential gate.
- **`lib/`** — the source-level standard library: strings, encoding, networking, HTTP, images, audio, GUI, and runtime support.
- **`tools/`** — the native FLC validation chain: function declarations, probes, bitmap, modification log, compiler version lookup, and version stamps.
- **`tools/ide/`** — the agent-native headless IDE prototype. Its introduction and design notes live in the separate [FLINT_CHAN_IDE](https://github.com/LinLVEO/FLINT_CHAN_IDE) repository.
- **`bitmap/`** — the current function bitmap projection.
- **`logs/`** — the append-only modification log.
- **`skill/`** — the operating contract for the validation system.
- **`apps/jumpjoy/`** — JumpJoy, the language showcase game.
- **`test/samples/`** — regression samples used by `boot\verify.ps1`.
- **`examples/`** — minimal FLINT_CHAN programs.
- **`site/`** — the bilingual documentation site. It documents the project, not how to learn the language.

## Run the compiler

Windows x64 only. A compiler binary is already here:

```powershell
.\hlc.exe examples\hello\hello.fl
.\examples\hello\hello.exe
```

`hlc.exe` finds `lib\` beside itself. If you move the executable, move `lib\` too. Rebuilding from source requires MinGW-w64 `gcc`:

```powershell
cmd /c "gcc -O2 src\*.c -o hlc.exe"
```

## Version stamping

Version stamping is on by default: the compiler embeds a read-only `.flcstmp` section holding the SHA-256 of `hlc.exe`. By default it writes no sidecar. `-stamp-json` explicitly writes `<output>.stamp.json` with the full provenance record (compiler hash, artifact hash, every source file read, and arguments). `-stamp` remains a compatibility switch.

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# Optional: also write the sidecar and verify sources
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`stamp-check.exe` verifies the embedded compiler hash against the current `hlc.exe`; when a sidecar exists it also verifies the artifact hash and source list. `--sources` requires that sidecar. `validate --artifact` is optional; without it the version-stamp step is reported as unchecked and the probe still runs.

## Behavior derivation (pure FLC)

The compiler's `-debugmax` mode adds global-variable and data-section metadata to `<output>.dbg.json` on top of the line, frame and local-variable data produced by `-debug`. The derivation tool is itself written in FLC: it launches the target, installs entry/exit breakpoints and reads parameters, locals, global state and return values. Its output describes sampled executions, not a complete semantic proof.

```powershell
.\hlc.exe -debugmax -o tmp\classify.exe examples\behavior\classify.fl
.\tools\behavior\derive.cmd --exe tmp\classify.exe --func classify
.\tools\behavior\derive.cmd --source examples\behavior\classify.fl --func classify --args "..."
```

With `--source`, the tool compiles using `-debugmax` automatically; every `CALL`/`EXIT` pair is one actual call of the target function.

## Complete decompile view (pure FLC tool)

The compiler's `-decompile` mode writes `<output>.dbg.fl`: a complete decompiled view alongside the `-debugmax` information, function addresses, entry/exit addresses, parameters, locals, globals and control flow. The view covers every function, rather than a single extracted snippet.

```powershell
.\hlc.exe -decompile -o tmp\classify.exe examples\behavior\classify.fl
.\tools\decompile\decompile.cmd --exe tmp\classify.exe --func classify
.\tools\decompile\decompile.cmd --source examples\behavior\classify.fl --func classify --behavior
```

`decompile.cmd` and its executable are written in FLC. With `--behavior`, the same command prints the selected decompiled function and then runs behavior derivation to append one actual entry/exit/return observation. Artifacts without `.dbg.fl` need to be rebuilt with `-decompile`. This is a compiler-IR decompile view; it does not claim to recover original source from an arbitrary bare binary.

## TIOW: Thinking Instead of Words

TIOW is a method: keep behaviour judgements in executable structure instead of prose. This repository is an implementation of the method; the implementation has no separate name.

The active implementation is the native FLC chain in `tools/`:

```powershell
.\tools\system-gate.exe scan
.\tools\system-gate.exe probe --all
.\tools\system-gate.exe validate --all
.\tools\system-gate.exe bitmap sync
.\tools\system-gate.exe log --kind function_decl --limit 20
```

- A function declaration names a `file + function`, its version, its text hash, and a permanent coordinate.
- Missing or duplicate declarations, version drift, text-hash drift, and coordinate problems are reported by the native scanner and probe.
- The bitmap and modification log are the current projections and history of declaration changes.
- The current chain has no sample layer and does not depend on the old tower system. It checks structure and provenance, not behavioural equivalence; `boot\verify.ps1` and `test/samples/` cover behaviour.
- The operating contract is in `skill/SKILL.md`.

## Language showcase

JumpJoy is a playable Windows game written in FLINT_CHAN:

```powershell
.\hlc.exe apps\jumpjoy\main.fl -o apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe
.\apps\jumpjoy\jumpjoy.exe -probe
```

## Status and limitations

FLINT_CHAN is experimental, not finished.

- Windows x64 is the only target.
- No generics, no threads/concurrency, no package manager; `module` / `import` v0 exists.
- Safety work — default-safe semantics, explicit `unsafe`, slices, `defer`, generation handles — is in progress.
- The IDE is an agent full-chain development environment. Human-facing IDE use is deliberately not part of the plan.
- The repository's executable checks are the authority; the docs only index them.

## Repository map

| Path | What it is |
|---|---|
| `hlc.exe` | Prebuilt Windows x64 compiler |
| `src/` | C compiler core |
| `boot/` | FLINT_CHAN self-hosted compiler |
| `lib/` | Standard library and GUI support |
| `tools/` | Native FLC validation chain |
| `tools/ide/` | Agent-native headless IDE prototype; intro in [FLINT_CHAN_IDE](https://github.com/LinLVEO/FLINT_CHAN_IDE) |
| `bitmap/` | Current function bitmap |
| `logs/` | Append-only modification log |
| `skill/` | Validation system operating contract |
| `apps/jumpjoy/` | Language showcase game |
| `test/samples/` | Boot regression samples |
| `examples/` | Minimal programs |
| `site/` | Bilingual documentation site |

## Documentation site

<https://linlveo.github.io/FLINT_CHAN/>

The site covers the project overview, compiler architecture, TIOW, native tools, and the JumpJoy showcase. Language and API behaviour are defined by the source and executable checks in the repository.

## License

Source MIT (`LICENSE`); documentation CC BY 4.0.
