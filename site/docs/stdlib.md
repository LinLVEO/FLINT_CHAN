# FLINT 标准库

FLINT 的标准库**不是预编译库**：`lib\` 下的一组 `.fl` 源文件就是标准库。程序用
`include "xxx.fl"` 把某个模块的源码并进当前编译单元，编译器和这些源码一起产出 PE，
没有独立的链接步骤，也没有随编译器分发的 `.lib` / `.dll`。

`include` 的解析顺序是**当前文件所在目录 → 编译器 exe 所在目录的 `lib\`**。因此装在
`hlc.exe` 旁边的库，程序里写 `include "str_lib.fl"` 就能直接用，不必拷贝路径。

## Abstract (English)

This document is the guide to FLINT's standard library: a set of source-level `.fl`
modules under `lib/`, pulled into a program with `include`, never precompiled or linked.
It lists every module with its purpose and public entry points, then shows a complete
minimal program built from the dynamic-string and number modules. It closes with the
conventions the sources actually state: NUL-terminated byte strings, caller-owned
buffers, allocation ownership for `Buf` and `Str`, views that never copy, fixed-slot
containers, and the language limits that shape these interfaces. Every quantity is
either omitted or taken from the source tree; when this page and the source disagree,
the source and the probes win.

## 模块总表

| 文件 | 一句话用途 | 主要入口 |
|---|---|---|
| `lib\buf_lib.fl` | 可增长字节缓冲，末尾恒留结尾 0，可直接当 `char*` 用 | `std::buf_init`、`std::buf_add`、`std::buf_addc`、`std::buf_s`、`std::buf_free` |
| `lib\chr_lib.fl` | 字符分类与 ASCII 大小写转换（`char` 按无符号字节处理） | `std::is_digit`、`std::is_alpha`、`std::is_space`、`std::to_upper`、`std::to_lower` |
| `lib\cn_lib.fl` | UTF-8 文本转本机 ANSI（中文 Windows 上是 GBK） | `std::cn_to_ansi`、`std::cn_to_ansi_n`、`std::cn_ansi`、`std::cn_ansi_cap` |
| `lib\codec_lib.fl` | 数据编码 / 校验 / 摘要：Base64、CRC-32、MD5 / SHA1 / SHA256、UTF-8 ↔ UTF-16（显式长度、二进制安全，失败响亮） | `std::b64_len`、`std::b64_encode`、`std::b64_decode`、`std::crc32`、`std::crc32_update`、`std::md5`、`std::sha1`、`std::sha256`、`std::utf16_len`、`std::utf8_to_utf16`、`std::utf16_to_utf8` |
| `lib\dstr_lib.fl` | 带长度与容量的动态字符串，自动扩容、NUL 结尾 | `std::str_init`、`std::str_add`、`std::str_addn`、`std::str_addint`、`std::str_s`、`std::str_free` |
| `lib\esc_lib.fl` | JSON 字符串反转义（含 `\uXXXX` → UTF-8），失败响亮返回 `-1` | `std::esc_json`（唯一公开入口；`esc_i*` 是内部件） |
| `lib\flgui.fl` | FLGUI 内核：ID、状态池、布局游标、命令表、裁剪、焦点、主题、动画 | `gui_init`、`gui_begin`、`gui_end`、`gui_push`、`gui_pool_get`、`gui_focus_get` |
| `lib\flgui_edit.fl` | 可编辑文本状态机：聚焦、打字、退格、确认、取消、光标条 | `gui_edit_init`、`gui_edit_put`、`gui_edit_backspace`、`gui_edit_commit`、`gui_edit_text`、`gui_edit_key` |
| `lib\flgui_widgets.fl` | FLGUI 控件层：标签、按钮、勾选、单选、滑块、滚动、弹层、可编辑文本域 | `gui_label`、`gui_button`、`gui_checkbox`、`gui_slider`、`gui_scroll_begin`、`gui_popup_begin` |
| `lib\flgui_win32.fl` | FLGUI 平台层：建窗、消息泵、输入采集、命令表渲染、ULW 上屏 | `gui_win_make`、`gui_win_surf`、`gui_win_pump`、`gui_win_input`、`gui_win_render`、`gui_win_show` |
| `lib\fmt_lib.fl` | 位置游标式拼缓冲：每个函数返回新位置，容量由调用方开 | `std::fmt_str`、`std::fmt_int`、`std::fmt_hex`、`std::fmt_char`、`std::fmt_end` |
| `lib\http_lib.fl` | HTTP/1.0 GET / POST、HTTPS GET（WinHTTP，走系统 TLS）、响应状态码与头解析、极简 JSON 数值取值。**`socket` 已统一为 `ptr`（2026-11-04），可与 `net_lib` 放进同一编译单元**；`http_get` 有参数校验（空指针／端口越界返 1，不再崩） | `std::http_get`、`std::http_post`、`std::https_get`、`std::https_ready`、`std::http_status`、`std::http_header`、`std::json_find`、`std::json_obj`、`std::json_num` |
| `lib\image_lib.fl` | 图像：BMP 读写（未压缩 24/32 位）、PNG/JPEG 等解码（GDI+，转自顶向下 RGBA） | `std::bmp_info`、`std::bmp_load`、`std::bmp_save`、`std::png_info`、`std::png_load` |
| `lib\io_lib.fl` | 整文件读写与流式文件句柄 | `std::file_read`、`std::file_write`、`std::file_exists`、`std::file_size`、`std::open`、`std::close` |
| `lib\json_lib.fl` | 完整 JSON 解析（建树，扁平节点池）：对象/数组/字符串/数字/true/false/null、反转义、错误输入响亮 -1 | `std::json_parse`、`std::json_type`、`std::json_child`、`std::json_next`、`std::json_key`、`std::json_str`、`std::json_num` |
| `lib\map_lib.fl` | 开放寻址哈希表，键为 0 结尾字节串，值按地址拷入定长槽 | `std::map_init`、`std::map_put`、`std::map_get`、`std::map_del`、`std::map_count`、`std::map_free` |
| `lib\math_lib.fl` | 整数数学：绝对值、最小/最大、夹取、百分比 | `std::abs`、`std::min`、`std::max`、`std::clamp`、`std::percent` |
| `lib\mem_lib.fl` | 字节块复制、填充、比较（`n` = 字节数） | `std::memcpy`、`std::memset`、`std::memcmp` |
| `lib\net_lib.fl` | 网络：TCP 客户端（连接 / 收发 / 关闭）、UDP 无连接收发（500ms 超时）、DNS 解析（IPv4，gethostbyname） | `std::tcp_ready`、`std::tcp_open`、`std::tcp_send`、`std::tcp_recv`、`std::tcp_close`、`std::udp_open`、`std::udp_send`、`std::udp_recv`、`std::udp_close`、`std::dns_resolve` |
| `lib\num_lib.fl` | 整数与十进制/十六进制文本互转 | `std::itoa`、`std::atoi`、`std::itohex`、`std::numlen` |
| `lib\runtime_lib.fl` | 运行时基础量：时钟 / 日期（Unix 秒、年月日时分秒、格式化、开机毫秒）、伪随机数（xorshift64*） | `std::time_now`、`std::time_format`、`std::time_ms`、`std::rand_next`、`std::rand_seed`、`std::rand_range` |
| `lib\slice_lib.fl` | 字符串切片 view：基址＋偏移＋长度，不拷贝、不改原串 | `std::slc_mk`、`std::slc_len`、`std::slc_at`、`std::slc_eq`、`std::slc_eqs`、`std::slc_copy` |
| `lib\str_lib.fl` | 定长缓冲上的 C 风格字符串操作 | `std::strlen`、`std::streq`、`std::strcmp`、`std::strcpy`、`std::strcat`、`std::strstr` |
| `lib\sys_lib.fl` | 系统上下文：环境变量、命令行参数、路径 / 目录操作、目录枚举、剪贴板文本、注册表读写（REG_SZ）、进程创建（同步 / 异步）、目录递归删除、文件时间 | `std::env_get`、`std::env_set`、`std::env_argc`、`std::env_arg`、`std::path_join`、`std::path_full`、`std::path_dir`、`std::path_name`、`std::path_ext`、`std::path_exists`、`std::path_mkdir`、`std::dir_open`、`std::dir_next`、`std::dir_close`、`std::clip_set_text`、`std::clip_get_text`、`std::reg_set_str`、`std::reg_get_str`、`std::reg_del_str`、`std::reg_del_key`、`std::proc_run_wait`、`std::proc_run_nowait`、`std::dir_remove_tree`、`std::file_mtime` |
| `lib\ui_lib.fl` | 自绘窗口工厂、文本/数字/矩形原语、拖动、图层表面 | `ui_make`、`ui_wndproc`、`ui_text`、`ui_num`、`ui_button`、`ui_drag_begin` |
| `lib\vec_lib.fl` | 泛型向量：定长槽容器，按地址拷入/拷出 | `std::vec_new`、`std::vec_push`、`std::vec_get`、`std::vec_len`、`std::vec_free` |

`lib\flgui*.fl` 四个模块是界面库，单独的用法、控件与限制见 [FLGUI](./flgui)。

## 用法示例（最小可编译程序）

把下面的程序存成任意目录下的 `stdlib_demo.fl`，用 `hlc.exe stdlib_demo.fl` 编译：
两个库都是自包含的（互不 include），`include` 会回退到编译器旁的 `lib\`。

```fl
// stdlib_demo.fl —— 动态字符串 + 数字格式化
include "dstr_lib.fl"
include "num_lib.fl"

int main() {
  struct Str s;
  s.p = 0; s.len = 0; s.cap = 0;          // 未初始化态 = 指针为 0，必须先清零再 init
  if (std::str_init(&s, 0) < 0) { return 1; }

  char num[16];
  std::itoa(2 + 3, num);                   // 写十进制并补结尾 0；缓冲由调用方给
  std::str_add(&s, "2 + 3 = ");
  std::str_add(&s, num);

  char *out = std::str_s(&s);              // NUL 结尾，可直接当 char* 用
  print([out, "\n"]);                      // print 收一个段列表（不是数组值）
  std::str_free(&s);
  return 0;
}
```

程序输出 `2 + 3 = 5`。

第二个示例用两个新库（`codec_lib.fl` ＋ `json_lib.fl`），同样存成 `stdlib_demo2.fl` 就能编：

```fl
// stdlib_demo2.fl —— SHA-256 + 解析一小段 JSON
include "codec_lib.fl"
include "json_lib.fl"

int nib(int v) {
  if (v < 10) { return 48 + v; }
  return 87 + v;          // 'a' - 10
}

int hex2(char *d, int at, int v) {
  d[at] = nib((v >> 4) & 15);
  d[at + 1] = nib(v & 15);
  return at + 2;
}

int main() {
  char dig[32];
  char hex[65];
  int i = 0;
  std::sha256("abc", 3, dig);
  while (i < 32) { hex2(hex, i * 2, dig[i] & 255); i = i + 1; }
  hex[64] = 0;
  print(["sha256(abc) = ", hex, "\n"]);

  char *src = "{\"name\":\"flint\",\"ver\":17}";
  int n = 0;
  struct JNode nodes[32];
  char out[64];
  int root = 0;
  int kid = 0;
  while (src[n] != 0) { n = n + 1; }
  root = std::json_parse(src, n, nodes, 32);
  if (root < 0) { print(["parse error\n"]); return 1; }
  kid = std::json_child(nodes, root);
  if (kid < 0) { return 1; }
  std::json_key(src, nodes, kid, out, 64);
  print(["first key   = ", out, "\n"]);
  std::json_str(src, nodes, kid, out, 64);
  print(["first value = ", out, "\n"]);
  return 0;
}
```

输出三行：首行是 `sha256(abc)` 的 64 位十六进制，后两行是 `first key   = name` ／
`first value = flint`。2026-11-03 实测：`hlc.exe` 编译通过、运行退出码 0。

同一个模式可以换成任何模块：`include "io_lib.fl"` 后用 `std::file_read` 整读文件；
`include "vec_lib.fl"` 后用 `std::vec_new` / `std::vec_push` 装任意定长槽；需要哈希表时
`include "map_lib.fl"`。**不要**再把被依赖的库单独 include 一次（例如用了 `vec_lib.fl`
就不要再 include `mem_lib.fl`，用了 `ui_lib.fl` 就不要再 include `num_lib.fl`）——
FLINT 的 `include` 没有守卫，重复并进同一份源码会撞重复定义。

## 约定与已知限制

以下每一条都能在对应 `.fl` 文件头的注释里找到出处；这里只做索引，不发明规则。

### 字符串与缓冲

- **`char*` = 以 0 结尾的字节串**。`std::strlen` / `strcpy` / `strcat` / `strstr` 都按这个
  约定工作；二进制数据不要依赖结尾 0，要用带长度的接口。
- **长度语义与 NUL 语义是两回事**：`std::file_read` 返回读到的字节数但**不补 0**；
  `std::esc_json` 收的是“指针＋长度”；`std::slc_at` 对内嵌 0 原样返回。把长度数据当
  字符串打印前，调用方要自己留位并补 0。
- **缓冲由谁给**：`str_lib.fl` / `fmt_lib.fl` / `num_lib.fl` / `mem_lib.fl` / `esc_lib.fl` /
  `slice_lib.fl` 都**不分配内存**，缓冲由调用方给，容量也由调用方保证。`fmt_*` 是位置
  游标式，不检查容量；`std::itoa` 需要调用方留够十进制位数，`std::itohex` 需要留够
  十六进制位数（具体见函数上方注释）。
- **库内静态缓冲是覆盖语义**：`std::cn_ansi` 返回库内全局缓冲，下一次调用立刻盖掉上一次
  的结果；容量用 `std::cn_ansi_cap()` 取，别手抄。要留住结果必须自己先拷走。该入口
  不可重入；`std::cn_to_ansi` / `std::cn_to_ansi_n` 无隐藏状态。
- **`esc_lib.fl` 有工作区上限**：单次输出超过上限会返回 `-1`（不截断），调用方要解更长的
  串请分块调用；容量常量在文件头与 `esc_json` 内同步。

### 所有权与生命周期

- **`Buf` / `Str`**：块由 `std::buf_init` / `std::str_init` 分配，由 `std::buf_free` /
  `std::str_free` 释放（都幂等）。`std::buf_s` / `std::str_s` 返回的指针**归容器所有**；
  任何会扩容的调用之后它立即失效；调用方不许自己 `VirtualFree`。
- **不许自追加**：把 `std::buf_s(&b)` / `std::str_s(&s)` 的返回值再喂回 `buf_add` /
  `str_add` 会因扩容先释放旧块而悬空。要自追加先把内容拷进临时缓冲。
- **`Slice` 不拥有内存**：`std::slc_mk` 只记“基址＋偏移＋长度”；原串被改写或释放后切片
  立即失效。`slc_mk` 不做越界检查（它拿不到原串真实长度），越界责任在调用方。
- **`Vec` / `Map` 按地址搬运定长槽**：`std::vec_push` 可能搬家，返回值必须写回
  （`v = std::vec_push(v, &x)`）；只保留拷进去的那份字节，不要留传入的地址。
  `std::vec_get` / `std::map_get` 返回的是**槽地址**，要拿满整槽请按地址 `memcpy`，
  不要用 `p[0]` 当完整值读。
- **`Map` 的键是拷贝**：`map_put` 立刻复制键字节，调用方的临时缓冲之后怎么变都不影响表。

### 数字与宽度

- **`int` 的宽度在语言里分几处口径**（变量/数组元素、`struct` 字段、指针下标的步长与
  读出宽度并不相同）。因此本组库内部一律把 `int*` 字段先赋给 `char*` 局部变量再逐字节
  存取，**不要自己在结构体指针字段上做 `p[i]` 算术**——那会静默错位。
- **算术按 32 位截断**：`Buf` / `Str` 的 `len` / `cap` 按 32 位口径计算，库内显式设了单块
  容量上限，超限一律**响亮返回 `-1`**，不静默越界（上限常量见 `buf_lib.fl` /
  `dstr_lib.fl` 文件头）。十进制字面量上限是 2147483647，
  更大的常量请写十六进制。
- **`std::abs` 对最小的负整数返回自身**（与 C 相同）；`std::percent` 在 `total <= 0` 时返回 0。

### 文件、网络与平台

- **`io_lib.fl` 是整文件一次读写**：读返回字节数、不补 0；写返回是否全部写入。文件大小
  走 32 位口径，超大文件不在支持范围；流式句柄用 `std::open` / `std::read` / `std::write` /
  `std::seek` / `std::tell` / `std::eof`（见文件头）。
- **`http_lib.fl` 分三条路（别混用）**：`std::http_get` / `std::http_post` 走自建 socket，
  只吃 **IPv4 字面地址**、HTTP/1.0 ＋ `Connection: close`，不跟重定向、不解析
  `Content-Length` / chunked；`std::https_get` 走系统 WinHTTP（TLS 交给系统证书库与
  1.2/1.3 协商，host 可以是**域名**，显式 NO_PROXY），定位是中低频取数。
  要完整解析 JSON 用 `json_lib.fl`；本库自带的 `json_find` / `json_obj` / `json_num`
  只做「按键取数」。
- **`std::http_get` 的输出参数与读取不要放进同一次调用**：先把结果写进变量，下一句再读
  （文件头把这条列为实测坑）。

### 语言侧约束（这些约束塑造了库的接口）

- 函数形参/实参上限 32；库接口超过这个量级时改用
  “结构体 in/out”（`http_lib.fl` 的 `struct HttpBuf` 就是例子）。
- `struct` 字段上限 128。
- **全局不支持指针**，`struct` 不能当全局变量；文件/字体/窗口句柄只能走局部 `int *`。
  库的全局载体只用标量或 `char` 数组。
- 没有 `#define` / `const`，所以库里的容量常量是“函数返回值或字面量＋注释”的形式
  （例如 `std::cn_ansi_cap()`、`esc_ibufcap()`），改容量时按注释里列出的同步点一起改。
- `include` 无守卫：库文件要么自包含，要么显式 include 自己的依赖；**用户只 include
  最上层那一个**。

## 自己验证

```powershell
# 在仓库根目录执行：编译并运行上面的示例
.\hlc.exe stdlib_demo.fl
.\stdlib_demo.exe
```

库的回归样本在 `test\`（`test\facts\` 下的 `f0*.fl` 覆盖 `Buf` / `Str` / `Slice` / `esc`
等模块）；文档与源码不一致时，**以源码与样本为准**，并应修这份文档。