# 工具

## 编译器来源戳

版本戳默认开启。`hlc.exe` 会在每个编译产物的 PE 里内嵌一个只读的 `.flcstmp` 节，记录生成它的编译器二进制 SHA-256；默认不写旁文件。加 `-stamp-json` 才会额外写 `<输出>.stamp.json`，记录产物哈希、编译器哈希、编译参数和所有读入源码的哈希。`-stamp` 保留为兼容开关。

```powershell
.\hlc.exe examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe

# 可选：写旁文件并复核源码
.\hlc.exe -stamp-json examples\hello\hello.fl
.\tools\stamp-check.exe examples\hello\hello.exe --sources
```

`tools\stamp-check.exe` 是原生 FLC 校验器：没有旁文件时核对内嵌戳和当前编译器；旁文件存在时额外核对产物哈希和源码清单；`--sources` 要求旁文件存在。`--sources` 会先按记录路径读取，再按产物所在目录解析相对路径。

## 编译器版本查询

`tools\compiler-version.fl` 是一个 FLC 程序，已知的编译器映射直接内嵌在源码里，每个编译版本一行：

```text
<sha256> : <大版本号>_<YYYYMMDDHHMMSS>
```

版本戳默认开启，编译它即可带上自己的编译器哈希：

```powershell
.\hlc.exe -o tools\compiler-version.exe tools\compiler-version.fl
.\tools\compiler-version.exe
```

运行时它先算 `hlc.exe` 的 SHA-256（依次找当前目录、自身目录或父目录，也可用第一个参数指定路径），与自身 `.flcstmp` 节里记录的编译器哈希对比，再查映射表输出对应版本。两者不一致会打印 `self-old` 并退出 1，说明检查器自己是用旧编译器编译的。小改只更新时间戳后缀；当前版本是 `0.1_20261220213840`。
