                                                     
 
           
                                                                     
                                                                            
 
                                                                             
                                                           
                                                      
                                  
 
                                   
                                                       
                                        
                                                          
 
                   

param(
  [string[]]$Only = @()
)

$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$test  = $PSScriptRoot
$root  = Split-Path $test -Parent
$flint = Join-Path $root 'hlc.exe'
$work  = Join-Path $test 'tmp\边界探针'
New-Item -ItemType Directory -Force -Path $work | Out-Null
if (-not (Test-Path -LiteralPath $flint)) { Write-Host "!! 找不到编译器: $flint"; exit 2 }

function GenFields([int]$n) { (1..$n | ForEach-Object { "  int f$_;" }) -join "`n" }

                                                                
function GenParams([int]$n) {
  $decl = (1..$n | ForEach-Object { "int p$_" }) -join ', '
  $sum  = (1..$n | ForEach-Object { "p$_ * $_" }) -join ' + '
  $call = (1..$n | ForEach-Object { '1' }) -join ', '
  $want = $n * ($n + 1) / 2
  'int pn(' + $decl + ') { return ' + $sum + '; }' + "`n" +
  'int main() { if (pn(' + $call + ') == ' + $want + ') { return 42; } return 7; }'
}

                                                                      
$cases = @(
                                         
  @{ n='struct_arr_field'; kind='ok';  code=80; note='struct 里的固定长度数组字段（v1.4.4）';
     src='struct S { int buf[4]; char nm[8]; }' + "`n" +
         'int main() { struct S s; s.buf[0] = 7; s.buf[3] = 8; s.nm[0] = 65; return s.buf[0] + s.buf[3] + s.nm[0]; }' }
  @{ n='struct_40fields';  kind='ok';  code=42; note='struct 40 字段（表里旧写 32，实际 64）';
     src=('struct Big {' + "`n" + (GenFields 40) + "`n}" + "`n" + 'int main() { struct Big b; b.f40 = 42; return b.f40; }') }
  @{ n='struct_128fields'; kind='ok';  code=42; note='struct **128** 字段（上限内侧；2026-09-27 由 64 抬到 128）—— 断言三处偏移 4/252/508';
     src=('struct Big {' + "`n" + (GenFields 128) + "`n}" + "`n" + 'int main() { struct Big b; b.f1 = 20; b.f64 = 8; b.f128 = 14; return b.f1 + b.f64 + b.f128; }') }
  @{ n='struct_c_layout';  kind='ok';  code=42; note='struct 真实 C 布局（字段可读写）';
     src='struct S { int a; int b; }' + "`n" + 'int main() { struct S s; s.a = 40; s.b = 2; return s.a + s.b; }' }
  @{ n='ptr_arith_deref';  kind='ok';  code=42; note='指针算术 + 解引用（64 位）';
     src='int main() { int g2[3]; int *p = &g2[0]; int *q = p + 2; *q = 9; return *q + 33; }' }
  @{ n='global_scalar_array'; kind='ok'; code=42; note='全局变量：int 标量与数组';
     src='int g[4];' + "`n" + 'int main() { g[0] = 7; g[3] = 35; return g[0] + g[3]; }' }
  @{ n='api_ptr_return';   kind='ok';  code=42; note='api 返回类型 ptr（64 位句柄/指针）⇒ 用 char*/int* 接';
     src='api kernel32 ptr GetCommandLineA();' + "`n" + 'int main() { char *p = GetCommandLineA(); if (p == 0) { return 1; } return 42; }' }
  @{ n='ptr_local_var';    kind='wall'; err="意外的关键字 'ptr'"; note='⚠️ ptr 只是 api 返回类型的关键字，**不能当变量类型**（要接就用 char* / int*）—— 本轮探针实测新发现';
     src='api kernel32 ptr GetCommandLineA();' + "`n" + 'int main() { ptr p = GetCommandLineA(); if (p == 0) { return 1; } return 42; }' }
  @{ n='param_four';       kind='ok';  code=42; note='内部函数参数 4 个（前 4 个走寄存器 rcx/rdx/r8/r9）';
     src='int four(int a, int b, int c, int d) { return a + b + c + d; }' + "`n" + 'int main() { return four(10, 11, 12, 9); }' }
  @{ n='param_six';        kind='ok';  code=42; note='内部函数参数 6 个 ⇒ 第 5、6 个走**栈参**（v1.4.26 由 4 抬到 32，规范 = MSDN x64 ABI）';
     src='int six(int a, int b, int c, int d, int e, int f) { return a * 1 + b * 2 + c * 4 + d * 8 + e * 16 + f * 32; }' + "`n" + 'int main() { if (six(1, 2, 3, 4, 5, 6) == 321) { return 42; } return 7; }' }
  @{ n='param_order';      kind='ok';  code=42; note='多参**求值顺序 = 右→左**（规范原文；计数器实参钉住：右→左得 54321）';
     src='int n;' + "`n" + 'int tick() { n = n + 1; return n; }' + "`n" + 'int ord(int a, int b, int c, int d, int e) { return a * 10000 + b * 1000 + c * 100 + d * 10 + e; }' + "`n" + 'int main() { if (ord(tick(), tick(), tick(), tick(), tick()) == 54321) { return 42; } return 7; }' }
  @{ n='param_dbl_stack';  kind='ok';  code=42; note='double 落在**栈参**上（第 8 个位置；规范：浮点第 5 个起也落栈）';
     src='int d8(int a, int b, int c, int d, int e, int f, int g, double h) { if (h > 3.0) { if (h < 3.5) { return 42; } } return 7; }' + "`n" + 'int main() { return d8(1, 2, 3, 4, 5, 6, 7, 3.25); }' }
  @{ n='param_32';         kind='ok';  code=42; note='上限**内侧**：32 个参数（28 个栈参 ⇒ 栈偏移到 248，逼出 disp32 形态）';
     src=(GenParams 32) }
  @{ n='func_ptr_local';   kind='ok';  code=42; note='函数指针（本地声明 + 间接调用）';
     src='int inc(int x) { return x + 1; }' + "`n" + 'int main() { int (*fp)(int); fp = &inc; return fp(41); }' }

                                                                               
  @{ n='api_str_modname_autoext'; kind='ok'; code=42; note='**字符串模块名**（`api "名字"`）：名字不含 `/` 时出端自动补 `.dll`（实测产物**导入**名 = `kernel32.dll`）；同族实测：写 `"kernel32.dll"` 不会补成 `.dll.dll`';
     src='api "kernel32" int GetTickCount();' + "`n" + 'int main() { if (GetTickCount() > 0) { return 42; } return 7; }' }
  @{ n='api_str_abs_path';  kind='ok';  code=42; note='字符串**模块名**写完整路径（含 `/`）⇒ **不补** `.dll`，由 loader 自己补后缀（实测能跑）；⚠️ 路径原样烧进产物（换机即失效）⇒ 生产写裸名';
     src='api "C:/Windows/System32/kernel32" int GetTickCount();' + "`n" + 'int main() { if (GetTickCount() > 0) { return 42; } return 7; }' }
  @{ n='slot_byte_split_mod256'; kind='ok'; code=42; note='`int` 是 8 字节**有符号**槽（语言里没有**无符号**整型）⇒ 拆字节一律 `% 256` **取模** ＋ **负数兜底**（实测裸 `%` 对 −31 给 −31，兜底后 225；断言 193 与 −31 两格）';
     src='int main() { int a = 193; int b = 0 - 31; int x = a % 256; if (x < 0) { x = x + 256; } int y = b % 256; if (y < 0) { y = y + 256; } if (x == 193) { if (y == 225) { return 42; } } return 7; }' }
  @{ n='vec_slot_roundtrip'; kind='ok'; code=193; note='通用容器在**无泛型**语言里的现实形态 = **8 字节槽 ＋ 取地址传值**（`lib\vec_lib.fl`）：`vec_push(v,&a)` 把 193 的 8 字节拷进槽、`vec_get` 取回原值（退出码 = 原值 193）';
     src='include "vec_lib.fl"' + "`n" + 'int main() { char *v = std::vec_new(4); int_64 a = 193; v = std::vec_push(v, &a); if (std::vec_len(v) == 1) { int_64 q = 0; std::memcpy(&q, std::vec_get(v, 0), 8); return (int)q; } return 7; }' }

                                                                        
                                                                          
                                       
                                                                  
                                                                     
                                                                  
                                                                                            
                                                                          
                                                     
  @{ n='scalar_slot4_stride'; kind='ok'; code=15; note='本地 `int` **标量槽 = 4 字节**（slot4，2026-11-05）：实测 `(&b)-(&a)` 与 `(&c)-(&b)` 都 = **−4**（后声明在低地址）⇒ 4 是**槽步长**；退出码 = 4 位掩码 1+2+4+8 = 15（两对距离各一位 ＋ 两对相等一位 ＋ 三槽互不踩踏一位）；若被扩回 8 字节槽 ⇒ 实测退 12';
      src=@'
int main() {
  int a; int b; int c;
  int d = (&b) - (&a);
  int e = (&c) - (&b);
  int ok = 0;
  if (d == 0 - 4) { ok = ok + 1; }
  if (e == 0 - 4) { ok = ok + 2; }
  if (d == e) { ok = ok + 4; }
  a = 11; b = 22; c = 33;
  if (a == 11) { if (b == 22) { if (c == 33) { ok = ok + 8; } } }
  return ok;
}
'@ }

                                             
  @{ n='param_33';         kind='wall'; err='参数最多 32 个';    note='内部函数参数 **33**（越过 v1.4.26 新上限 32；旧口径 4 见本文件历史）';
     src=(GenParams 33) }
                                                                    
                                                                       
  @{ n='global_ptr_var';   kind='ok'; code=42; note='全局指针变量（v1.10.0 起开放：int*/char*/double*/int_64*/uint_* 8 字节槽；v2.13.0 起 struct 指针也在内）';
     src='int *gp;' + "`n" + 'int main() { int x = 5; gp = &x; if (*gp == 5) return 42; return 1; }' }
  @{ n='global_struct';    kind='ok'; code=42; note='全局 struct（v2.13.0 起开放；.bss 全零语义，整体初始化仍拒）';
     src='struct S { int a; int b; }' + "`n" + 'struct S gs;' + "`n" + 'int main() { gs.a = 7; gs.b = 8; if (gs.a == 7 && gs.b == 8) return 42; return 1; }' }
                                                                 
  @{ n='struct_def_semicolon'; kind='wall'; err='顶层只允许'; note='**struct 定义后不能加分号**（C 要求分号，FLC 不要）：写了 `;` 会被当成顶层空语句 ⇒ E-SEM-F927。这是 C 程序员/LLM 的高频踩坑点（本轮三个模型全部按 C 写）';
     src='struct P { int x; int y; };' + "`n" + 'int main() { return 42; }' }
  @{ n='struct_global_array'; kind='ok'; code=42; note='全局 struct 数组（v2.13.0 的 struct 族全局；定义同样**不带分号**）—— 原探针只覆盖全局 struct 标量/指针，数组是空档';
     src='struct P { int x; int y; }' + "`n" + 'struct P pts[4];' + "`n" + 'int main() { pts[1].x = 5; pts[2].y = 37; return pts[1].x + pts[2].y; }' }
  @{ n='int_div_trunc'; kind='ok'; code=42; note='整数除法**向零截断**（-7/2 == -3，与 C 一致）—— 原探针只钉了 double→int 的截断，int/int 的负数行为是空档';
     src='int main() { if (-7 / 2 == -3) { return 42; } return 7; }' }
  @{ n='int64_shift_arith'; kind='ok'; code=42; note='`int_64` 的 `>>` 是**算术右移**（-8 >> 1 == -4）—— 原探针只钉了 uint_64 的逻辑右移';
     src='int main() { int_64 x = 0 - 8; if ((x >> 1) == 0 - 4) { return 42; } return 7; }' }
  @{ n='api_charparam_wall'; kind='wall'; err='api 参数类型只能是'; note='**api 形参只有 int / int_64 / uint_64 / double / ptr 五种**，`char*` 会被拒（要传字符串用 `ptr`）—— 2026-12-13 写 flsvc 时实测（`api msvcrt int system(char*)` 直接红）';
     src='api msvcrt int system(char*);' + "`n" + 'int main() { return 42; }' }
  @{ n='global_struct_ptr'; kind='ok'; code=42; note='全局 struct 指针（v2.13.0 起开放；指针字段穿透 gsp->a 可用）';
     src='struct S { int a; }' + "`n" + 'struct S *gsp;' + "`n" + 'int main() { struct S s; s.a = 9; gsp = &s; if (gsp->a == 9) return 42; return 1; }' }
  @{ n='char_array_init';  kind='wall'; err='数组暂不支持整体初始化'; note='char 数组不能整体初始化';
     src='int main() { char s[4] = "abc"; return s[0]; }' }
  @{ n='adjacent_strings'; kind='wall'; err="期望 ';'";           note='相邻字符串字面量不拼接';
     src='int main() { char *s = "ab" "cd"; return 42; }' }
  @{ n='sizeof';           kind='wall'; err='只接受类型或变量名'; note='**`sizeof` 2026-11-04 起支持**（`sizeof(int)` / `sizeof(struct S)` / `sizeof(变量名)`）——本条钉的是它的**边界**：`sizeof(表达式)` 明确拒收';
     src='int main() { int x = 4; return sizeof(x + 1); }' }
  @{ n='c_cast';           kind='ok';   code=42; note='C 风格转型 (int)d —— **v1.8.0 起支持**（原 wall 用例按边界表订正：double→int 截断向零，3.9 → 3）';
     src='int main() { double d = 3.9; int x = (int)d; if (x == 3) { return 42; } return 7; }' }
  @{ n='long_long';        kind='wall'; err="未声明的变量 'long'";  note='`long long` 这种 C 写法不认 —— **不等于"没有 64 位类型"**：64 位整数要写 `int_64`（v1.7.0 起支持，见 TY_INT64）。本条只钉「`long` 关键字不存在」这一件事';
     src='int main() { long long x = 5; return 42; }' }
  @{ n='amp_api';          kind='wall'; err='需带括号调用';        note='&外部API名 不支持（要回调 → 库侧按 id 分派）';
     src='api kernel32 int GetTickCount();' + "`n" + 'int main() { int *p = &GetTickCount; return 42; }' }
  @{ n='fields_129';       kind='wall'; err='结构体字段上限 128';  note='struct 字段上限 128（2026-09-27 由 64 抬到 128；更早旧写 32）';
     src=('struct Big {' + "`n" + (GenFields 129) + "`n}" + "`n" + 'int main() { struct Big b; b.f129 = 42; return b.f129; }') }

  @{ n='str_escape_unknown'; kind='wall'; err='未知转义'; note='字符串**转义**只认少数几个 ⇒ 路径写 `"E:\FLINT-lab"` 报「未知转义」（Windows 路径必须写 `/`；`\q` 这类也拒）';
     src='int main() { char *s = "E:\FLINT-lab"; return 42; }' }
  @{ n='api_ret_type_char'; kind='wall'; err='api 返回类型须为 int / int_64 / uint_64 / void / ptr / double'; note='api 返回类型只有这六种（`char` / `long` 都拒；`int_64`/`uint_64` 2026-11-04 起已开，`double` 能编）';
     src='api kernel32 char GetTickCount();' + "`n" + 'int main() { return 42; }' }
  @{ n='api_modname_dot'; kind='wall'; err='api 返回类型须为 int / int_64 / uint_64 / void / ptr / double'; note='**裸模块名不吃 `.`**：写 `api kernel32.dll` 被读成「模块名 kernel32 ＋ 返回类型 dll」⇒ 报的是返回类型那句（**文案指错方向**，报错列落在 `.` 之后）；要带 `.dll` 得用字符串形式';
     src='api kernel32.dll int GetTickCount();' + "`n" + 'int main() { return 42; }' }
  @{ n='api_double_param'; kind='wall'; err="api 声明期望 ')'"; note='**api 形参只写类型、不写形参名**：`double x` 的 `x` 报语法错（类型本身 int/int_64/uint_64/double/ptr 都支持；`POINT` 这类按值 8 字节结构仍传不了）';
     src='api msvcrt double sqrt(double x);' + "`n" + 'int main() { return 42; }' }

                                                                            
                                                             
                                                                
                                                      
  @{ n='api_modname_over63'; kind='wall'; err='导入模块名过长：写出名最长 63 字节，现在 74 字节'; note='（B1-3 修好，原 gap）**模块名写出名硬上限 63 字节**：裸短名会自动补 `.dll`，那 4 个字节**也算在内** ⇒ 70 个 `A` = 74 字节。改前是**静默截断**（编译 exit 0、产物文件里只剩 63 个 `A`、启动期 0xC0000135）；现在默认档编译期硬错，文案给"最长 63 字节 / 现在 74 字节"';
     src='api "' + ('A'*70) + '" int GetTickCount();' + "`n" + 'int main() { return 42; }' }
                                                                    
                                             
  @{ n='int_arg_to_ptr_param'; kind='wall'; err='地址形参需要指针'; note='v1.4.27（卡 T-20261012-210751）**本刀修好**：值（int 变量/字面量/算术结果）→ int*/char*/struct* 形参，默认档即编译期硬错。旧文案是 kind=gap（静默通过，实测退出码 1）；真 flint 与 boot 双端同口径';
     src='int f(int *p) { return 1; }' + "`n" + 'int main() { int x = 5; return f(x); }' }
  @{ n='ptr_arg_to_int_param'; kind='wall'; err='地址值不能装进 int 形参'; note='v1.4.27（卡 T-20261012-210751）**本刀修好**：指针/取址/数组名/字符串/new → int 形参，默认档即编译期硬错。旧文案是 kind=gap（静默截断，实测退出码是垃圾值：本轮 -962725512、工单记 1242561464，每次不同 ⇒ 正是"栈上残渣"）；双端同口径';
     src='int f(int n) { return n; }' + "`n" + 'int main() { int x = 5; int *p = &x; return f(p); }' }

                                                                                       
                                                                               
                                                                      
                                              
                                                                    
                                                                      
                                                                                  
  @{ n='api_modname_63_ok'; kind='ok'; code=42; note='模块名写出名 **63 字节**（上限内侧）必须编过**且产物能加载**：`C:/Windows/System32//` ＋ 17×`./` ＋ `kernel32` = 63 字节（含 `/` ⇒ 不补后缀），导入名原样烧进产物、由 loader 解析';
     src='api "C:/Windows/System32//' + ('./'*17) + 'kernel32" int GetTickCount();' + "`n" + 'int main() { if (GetTickCount() > 0) { return 42; } return 7; }' }
  @{ n='api_modname_path64'; kind='wall'; err='导入模块名过长：写出名最长 63 字节，现在 64 字节'; note='同族路径的**外侧 1 字节**（单斜杠基址 `C:/Windows/System32/` ＋ 18×`./` ＋ `kernel32`）= 64 字节 ⇒ 默认档编译期硬错（改前：编译 exit 0、产物导入名被从尾部砍成 63 字节的"半个路径"、启动期 0xC0000135 —— 本刀实测过）';
     src='api "C:/Windows/System32/' + ('./'*18) + 'kernel32" int GetTickCount();' + "`n" + 'int main() { return 42; }' }

                                                                    
                                                                        
                                                                                        
                                                                   
                                                             
                                                                 
                                                       
  @{ n='global_init_expr'; kind='wall'; err='全局变量初值只支持一个字面量'; note='**表达式**尾巴：`int g = 0 - 1;`（改前编译 exit 0、g == 0 ⇒ 值静默错）';
     src='int g = 0 - 1;' + "`n" + 'int main() { return 42; }' }
  @{ n='global_init_var'; kind='wall'; err='全局变量初值只支持一个字面量'; note='尾巴里是**变量**：`int g = 1 + x;`（改前最坏的一条 —— 编译 exit 0、g == 1、且绕过了「初值必须是编译期常量」这道既有判据）';
     src='int x = 5;' + "`n" + 'int g = 1 + x;' + "`n" + 'int main() { return 42; }' }
  @{ n='global_init_garbage'; kind='wall'; err='全局变量初值只支持一个字面量'; note='**纯垃圾尾巴**（连运算符都没有）：`int g = 7 9 ;`（改前编译 exit 0、g == 7 —— 旧实现是"读到第一个字面量就闭眼跳到 ;"）';
     src='int g = 7 9 ;' + "`n" + 'int main() { return 42; }' }
  @{ n='global_init_neglit_ok'; kind='ok'; code=42; note='上限内侧（合法形态不许被误伤）：一字面量 ＋ 一元正负号 ⇒ `int g = -5;` 必须能编**且值真是 -5**（防"一刀切把负号字面量也拦了"）';
     src='int g = -5;' + "`n" + 'int main() { if (g == 0 - 5) { return 42; } return 7; }' }

                                                                             
                                                                          
                                                                    
                                                      
                                                       
                                                            
  @{ n='api_str_modname_print'; kind='ok'; code=42; note='字符串模块名 ＋ 同文件 `print([...])`：注入的 `lib_print.fl` 不许把这条声明挡在身后（改前真 flint 报「api 声明必须放在文件最顶部（任何 struct/函数之前）」且指向**第 1 行第 1 列**；boot 侧同一份源码 exit 0 ⇒ 双端不一致的假拒绝）';
     src='api "kernel32.dll" int GetTickCount();' + "`n" + 'int main() { print(["b14 ok\n"]); if (GetTickCount() > 0) { return 42; } return 7; }' }

                                                                       
                                          
                                                                     
  @{ n='cast_scalar_values'; kind='ok'; code=42; note='C 风格转型的全部数值行：int_64→int 取低 32 位、int→int_64 符号扩展、int→char 模 256、char→int 零扩展、int→double、double→int 截断、int_64↔double；并钉优先级 `(int)3*2+1=7` 与 `(int)(1+2)*3=9`';
     src=@(
       'int main() {'
       '  int_64 a = 8589934597;'
       '  int x1 = (int)a;'
       '  int_64 b = 0 - 5;'
       '  int_64 x2 = (int_64)b;'
       '  int q = 300;'
       '  int x3 = (char)q;'
       '  char cc = 200;'
       '  int x4 = (int)cc;'
       '  int_64 x5 = (int_64)cc;'
       '  double d = (double)7;'
       '  int x6 = (int)3.9;'
       '  int_64 x7 = (int_64)3.9;'
       '  int_64 big = 1234567890123;'
       '  double d2 = (double)big;'
       '  int x8 = (int)(d2 == 1234567890123.0);'
       '  int p1 = (int)3 * 2 + 1;'
       '  int p2 = (int)(1 + 2) * 3;'
       '  int bad = 0;'
       '  if (x1 != 5) { bad = 1; }'
       '  if (x2 != 0 - 5) { bad = 1; }'
       '  if (x3 != 44) { bad = 1; }'
       '  if (x4 != 200) { bad = 1; }'
       '  if (x5 != 200) { bad = 1; }'
       '  if (!(d == 7.0)) { bad = 1; }'
       '  if (x6 != 3) { bad = 1; }'
       '  if (x7 != 3) { bad = 1; }'
       '  if (x8 != 1) { bad = 1; }'
       '  if (p1 != 7) { bad = 1; }'
       '  if (p2 != 9) { bad = 1; }'
       '  if (bad == 0) { return 42; }'
       '  return 7;'
       '}'
     ) -join "`n" }
  @{ n='cast_struct_wall'; kind='wall'; err='不支持 struct 转型'; note='(struct S)值：struct 没有整体值语义 ⇒ 编译期硬错（v1 边界，不让它静默退化成地址/字段猜测）';
     src='struct S { int a; }' + "`n" + 'int main() { struct S s; s.a = 1; return (struct S)s; }' }
  @{ n='cast_void_wall'; kind='wall'; err='不支持 (void) 转型'; note='(void)值：FLINT 没有 void 值 ⇒ 编译期硬错（要丢弃结果就写成表达式语句）';
     src='int main() { int x = 5; return (void)x; }' }
  @{ n='cast_addr_to_int_wall'; kind='wall'; err='地址值不能装进 int'; note='(int)指针：T1 边界的正向（地址值是 64 位，int 只有 4 字节）⇒ 编译期硬错，不静默截断';
     src='int main() { int x = 5; int *p = &x; return (int)p; }' }
  @{ n='cast_int_to_ptr_wall'; kind='wall'; err='整数不能转指针'; note='(int*)整数：T1 边界的反向 ⇒ 编译期硬错（空指针请写 int *p = 0;）';
     src='int main() { int x = 5; int *q = (int*)x; return *q; }' }
  @{ n='cast_array_wall'; kind='wall'; err='不支持数组转型'; note='(int[3])值：数组没有整体值语义 ⇒ 编译期硬错（要字节视图请用 char*）';
     src='int main() { int a[3]; return (int[3])a; }' }
  @{ n='cast_char_from_double_wall'; kind='wall'; err='不支持 (char)double'; note='(char)double 未列入 v1 口径（只给了 (int)/(int_64) 的 double 截断）⇒ 编译期硬错，让两步写清而不是猜越界规则';
     src='int main() { return (char)1.5; }' }

                                                                                            
                                                 
                                                                                        
                                                                
  @{ n='uint_eval_semantics'; kind='ok'; code=42; note='uint_32/uint_64 的回绕、无符号除模、逻辑右移、无符号比较、混合提升（uint_32+int→uint_32 / uint_32+int_64→int_64 / int_64+uint_64→uint_64）、uint_8 存储回绕';
     src=@(
       'int main() {'
       '  uint_32 a = 0; a = a - 1;'
       '  uint_64 b = 0; b = b - 1;'
       '  uint_8 c = 255; c = c + 1;'
       '  int i = 0 - 1;'
       '  int_64 i64 = 0 - 1;'
       '  uint_64 u64 = 0; u64 = u64 - 2;'
       '  int bad = 0;'
       '  if (a / 2 != 2147483647) { bad = 1; }'
       '  if (a % 10 != 5) { bad = 1; }'
       '  if (a >> 1 != 2147483647) { bad = 1; }'
       '  if (!(a > 1)) { bad = 1; }'
       '  if (a < 1) { bad = 1; }'
       '  if (b / 10 != 1844674407370955161) { bad = 1; }'
       '  if (b % 3 != 0) { bad = 1; }'
       '  if (b >> 1 != 9223372036854775807) { bad = 1; }'
       '  if (c != 0) { bad = 1; }'
       '  if (a + i != 4294967294) { bad = 1; }'
       '  if (i64 + u64 != (uint_64)0 - 3) { bad = 1; }'
       '  if (!((i64 + u64) > 0)) { bad = 1; }'
       '  if (a + i64 != 4294967294) { bad = 1; }'
       '  if (bad == 0) { return 42; }'
       '  return 7;'
       '}'
     ) -join "`n" }
  @{ n='uint_decl_and_print'; kind='ok'; code=42; note='uint_* 的声明位置（全局/局部/形参/返回/数组/struct 字段/struct 定长数组字段/指针/for 头）+ print 与 str 两条腿的无符号十进制';
     src=@(
       'struct US { uint_64 f; uint_8 buf[4]; }'
       'uint_32 gu = 7;'
       'uint_64 gbig(uint_64 x) { return x + 1; }'
       'int main() {'
       '  struct US s;'
       '  s.f = 0; s.f = s.f - 1;'
       '  s.buf[3] = 7;'
       '  uint_64 a[2]; a[1] = 5;'
       '  char *cp = (char *)a;'
       '  uint_64 v = 42; uint_64 *p = &v;'
       '  uint_32 s32 = 0;'
       '  for (uint_32 k = 0; k < 5; k = k + 1) { s32 = s32 + k; }'
       '  char *t = str(["<", (uint_32)0 - 1, "|", (uint_64)0 - 1, ">"]);'
       '  int bad = 0;'
       '  if (cp[8] != 5) { bad = 1; }'
       '  if (s.buf[3] != 7) { bad = 1; }'
       '  if (*p != 42) { bad = 1; }'
       '  if (s32 != 10) { bad = 1; }'
       '  if (gu - 8 != (uint_32)0 - 1) { bad = 1; }'
       '  if (gbig((uint_64)0 - 1) != 0) { bad = 1; }'
       '  print([t, "\n"]);'
       '  print(["P", (uint_32)0 - 1, "Q", (uint_64)0 - 1, "R", (uint_8)300, "S\n"]);'
       '  if (bad == 0) { return 42; }'
       '  return 7;'
       '}'
     ) -join "`n" }
  @{ n='uint_narrow_assign_wall'; kind='wall'; err='不能把 uint_64 赋给 int'; note='uint_64 → int 隐式收窄：会静默丢掉高 32 位 ⇒ 编译期硬错（要收窄请显式 (int)值）';
     src='int main() { uint_64 u = 0 - 1; int i = u; return i; }' }
  @{ n='uint_from_double_wall'; kind='wall'; err='不能把 double 赋给 uint_32'; note='double → uint_* 隐式转换：跨浮点只走显式转型（(uint_32)d 走 int 截断再取模）⇒ 编译期硬错';
     src='int main() { double d = 1.5; uint_32 u = d; return u; }' }
  @{ n='uint_to_double_wall'; kind='wall'; err='无符号整数不能隐式转 double'; note='uint_32 → double 隐式：跨浮点必须显式转型（显式 (double)u 已实现正确转换：uint_32 零扩展、uint_64 高位分支）⇒ 按 SPEC 口径硬错';
     src='int main() { uint_32 u = 1; double d = u; return 0; }' }
  @{ n='uint_new_wall'; kind='wall'; err="暂不支持"; note='new uint_64：堆负载按类型分派还没做（与 new int_64 同一道墙）⇒ 编译期硬错';
     src='int main() { uint_64 *p = new uint_64; return 0; }' }
  @{ n='uint_switch_wall'; kind='wall'; err='switch 的条件暂不支持 64 位'; note='switch 条件是 uint_64：跳转表是 32 位比较 ⇒ 编译期硬错（uint_32 允许）';
     src='int main() { uint_64 u = 1; switch (u) { case 1: return 1; } return 0; }' }
)

                                                                    
$rows = @(); $bad = 0
foreach ($c in $cases) {
  if ($Only.Count -gt 0) {
    $hit = $false
    foreach ($k in $Only) { if ($c.n -like "*$k*") { $hit = $true } }
    if (-not $hit) { continue }
  }
  $f  = Join-Path $work ($c.n + '.fl')
  $ex = Join-Path $work ($c.n + '.exe')
  Set-Content -LiteralPath $f -Value $c.src -Encoding ASCII
  if (Test-Path -LiteralPath $ex) { Remove-Item -LiteralPath $ex -Force }
  $out = & $flint $f -o $ex 2>&1
  $cc  = $LASTEXITCODE
  $msg = (($out -join ' ') -replace '\s+', ' ')

  $expect = ''; $actual = ''; $okrow = $false
  switch ($c.kind) {
    'ok' {
      $expect = "编译通过 + 退出码 $($c.code)"
      if ($cc -ne 0) { $actual = "编译失败 (exit=$cc)" }
      else {
        & $ex | Out-Null
        $rc = $LASTEXITCODE
        $actual = "退出码 $rc"
        if ($rc -eq $c.code) { $okrow = $true }
      }
    }
    'gap' {
      $expect = '编译通过（已知静默缺口）'
      if ($cc -eq 0) {
        & $ex | Out-Null
        $actual = "编译通过（实测退出码 $LASTEXITCODE）"; $okrow = $true
      } else { $actual = "已经被拦住 (exit=$cc) —— 缺口可能已修，去订正边界表" }
    }
    'wall' {
      $expect = "编译失败 + 文案含「$($c.err)」"
      if ($cc -eq 0) { $actual = '竟然编译通过了' }
      else {
        $has = $msg.Contains($c.err)
        $actual = if ($has) { '已拒绝（文案一致）' } else { '已拒绝但文案不含关键词' }
        $okrow = $has
      }
    }
  }
  if (-not $okrow) { $bad++ }
  $rows += [pscustomobject]@{ 用例 = $c.n; 类型 = $c.kind; 边界 = $c.note; 期望 = $expect; 实测 = $actual; 结果 = if ($okrow) { 'OK' } else { '!! 不符' } }
}

Write-Host ''
Write-Host '===== FLINT 边界探针（真值源）====='
Write-Host ("编译器: " + $flint)
Write-Host ("用例数: " + $rows.Count)
Write-Host ''
$rows | ForEach-Object { "{0,-24} {1,-4} {2,-6} {3}" -f $_.用例, $_.类型, $_.结果, $_.实测 }
Write-Host ''
if ($bad -gt 0) {
  Write-Host "---- 不符的条目（$bad 条）----"
  $rows | Where-Object { $_.结果 -ne 'OK' } | ForEach-Object { "  [{0}] {1}`n      期望: {2}`n      实测: {3}`n      边界: {4}" -f $_.类型, $_.用例, $_.期望, $_.实测, $_.边界 }
  Write-Host ''
  Write-Host "边界探针：$bad 条不符 ⇒ exit 1（要么实现变了、要么边界表该订正）"
  exit 1
}
Write-Host ("边界探针：{0}/{0} 全绿 —— 与记忆/SPEC 的边界表一致" -f $rows.Count)
exit 0
