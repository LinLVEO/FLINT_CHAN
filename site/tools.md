# Tools

## Compiler provenance stamp

Version stamping is on by default. `hlc.exe` embeds a read-only `.flcstmp` section in every compiled executable recording the SHA-256 of the compiler binary that built it; no sidecar is written by default. `-stamp-json` explicitly adds `<output>.stamp.json` recording the artifact hash, compiler hash, arguments, and the hash of every source file read. `-stamp` remains as a compatibility switch.

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# Optional: write the sidecar and verify sources
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`tools\stamp-check.exe` is a native FLC checker: without a sidecar it verifies the embedded stamp and current compiler; when a sidecar exists it also verifies the artifact hash and source list; `--sources` requires a sidecar. With `--sources`, recorded paths are tried as-is first, then relative to the artifact directory.

## Compiler version lookup

`tools\compiler-version.fl` is a FLINT_CHAN program with the known compiler map embedded in its source, one line per build:

```text
<sha256> : <major>_<YYYYMMDDHHMMSS>
```

Version stamping is on by default, so compiling it is enough to carry its own compiler hash:

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

At runtime it hashes `hlc.exe` (current directory, then its own directory or the parent directory, or the path in the first argument), compares the result with the compiler hash embedded in its own `.flcstmp` section, and then looks up the version. A mismatch prints `self-old` and exits 1: the checker itself was built by an older compiler. Minor changes update only the timestamp suffix; the current version is `0.1_20261220213840`.
