                                                
      
                                                
                                                       
                                                            
                                                                           
                                      
  
                          
                                                
                                
                                                        
                                                   
                                                       
                                                                
                  
                                                            

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "diag_ids.h"                                           
#include "diag_help.h"                                

#include "flint.h"
#include "slotmap.h"
#include "stamp.h"

                                                       
                                                      
                                          
//@fn 1 d2b875baa63fced05d03124eb2e8c4bc099c8e503a037471048fbcdb5bec907b #01371
static int run_program(const char *exe_path) {
  char cmd[4096];
  STARTUPINFOA si;
  PROCESS_INFORMATION pi;
  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(si);
  ZeroMemory(&pi, sizeof(pi));
  snprintf(cmd, sizeof(cmd), "\"%s\"", exe_path);
  if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
    fprintf(stderr, "hlc: 无法运行 %s（错误码 %lu）\n", exe_path, (unsigned long)GetLastError());
    return -1;
  }
  WaitForSingleObject(pi.hProcess, INFINITE);
  DWORD code = 1;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return (int)code;
}

                                                                           
                                      
                                               
//@fn 1 cd7b02f3f99c3782d8a657f3e323c6f95e42a1389acaba96a130ecb75807ccdc #01372
static char *build_out_path(const char *src) {
  static char buf[1024];
  const char *base = src;
  for (const char *q = src; *q; q++)
    if (*q == '\\' || *q == '/') base = q + 1;
  char name[512];
  snprintf(name, sizeof(name), "%s", base);
  size_t n = strlen(name);
  if (n > 3 && strcmp(name + n - 3, ".fl") == 0) name[n - 3] = '\0';
  CreateDirectoryA("build", NULL);            
  snprintf(buf, sizeof(buf), "build\\%s.exe", name);
  return buf;
}

                       
//@fn 1 d8b9c44d491bd3d27b5f84bfd7057340023df0b773142f5a6d21c88afef770f1 #01373
static char *read_file(char *path) {
  FILE *fp = fopen(path, "rb");
  if (!fp) return NULL;

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);

  char *buf = malloc((size_t)size + 2);
  size_t n = fread(buf, 1, (size_t)size, fp);
  fclose(fp);
  stamp_record_source(path, buf, n);

                               
  size_t w = 0;
  for (size_t i = 0; i < n; i++)
    if (buf[i] != '\r') buf[w++] = buf[i];
  buf[w] = '\n';
  buf[w + 1] = '\0';
  return buf;
}

                         
//@fn 1 ffc2e6d114310ea01d21fc8c86e9cdc86d8c6defbfaf28e4d5ece3842d1b9a9a #01374
static void print_tokens(Token *tok) {
  for (; tok->kind != TK_EOF; tok = tok->next) {
    switch (tok->kind) {
      case TK_IDENT: printf("IDENT  %.*s\n", tok->len, tok->loc); break;
      case TK_NUM:   printf("NUM    %d\n", tok->val); break;
      case TK_NUM64: printf("NUM64  %lld\n", tok->lval); break;                      
      case TK_STR:   printf("STR    %.*s\n", tok->slen, tok->sval); break;          
      case TK_DBL:   printf("DBL    %.17g\n", tok->dval); break;                 
      case TK_PUNCT: printf("PUNCT  %.*s\n", tok->len, tok->loc); break;
      case TK_EOF:   break;
    }
  }
  printf("EOF\n");
}

      
//@fn 1 a542cb5aad606f2bb1a726f4eac909351317dfb3e538bd1bdbb1c4591ef50ba2 #01375
static int write_file(char *path, const uint8_t *data, size_t len) {
  FILE *fp = fopen(path, "wb");
  if (!fp) return 0;
  size_t n = fwrite(data, 1, len, fp);
  fclose(fp);
  return n == len;
}

                           
//@fn 1 4b063fe706d05477489a6d7309109b6545919bbeead46ef5475a8165b7fec4aa #01376
static char *default_out(char *src_path) {
  static char out[1024];
  snprintf(out, sizeof(out), "%s", src_path);
  char *dot = strrchr(out, '.');
  if (dot && dot != out) *dot = '\0';
  strncat(out, ".exe", sizeof(out) - strlen(out) - 1);
  return out;
}

                                                        
                                              
                                               
                                                            
//@fn 1 643e07f6698733731d03b614167fcd1e1aa6e51470ff1790471b772de5803295 #01377
static int explain_diag(const char *raw) {
  char buf[64];
  int n = 0;
  for (const char *p = raw; *p && n < 60; p++) {
    if (*p == '[' || *p == ']' || *p == ' ' || *p == '\t') continue;
    buf[n++] = (*p >= 'a' && *p <= 'z') ? (char)(*p - ('a' - 'A')) : *p;
  }
  buf[n] = '\0';
  if (n == 0) {
    fprintf(stderr, "用法: hlc --explain <诊断码>（例：hlc --explain E-GEN-5FDA）\n");
    return 1;
  }

                                           
  const char *msg = NULL;
  for (int i = 0; i < DIAG_ID_COUNT; i++) {
    const char *id = DIAG_ID_TABLE[i].id;
    if (id[0] == '[' && strncmp(id + 1, buf, (size_t)n) == 0 && id[n + 1] == ']') {
      msg = DIAG_ID_TABLE[i].msg;
      break;
    }
  }

                                                    
  const DiagHelpEntry *hit = diag_help_for(buf);

  if (!msg && !hit) {
    fprintf(stderr, "未知诊断码: %s（修法表已收录 %d 条；用 hlc --help 看用法）\n", buf, DIAG_HELP_COUNT);
    return 1;
  }
  printf("%s", buf);
  if (msg) printf("  %s\n", msg); else printf("\n");
  if (hit) {
    printf("  为什么：%s\n", hit->why);
    printf("  怎么改：%s\n", hit->fix);
    return 0;
  }
  printf("  （这条还没手写修法；原文案见上，可对照编译报错行处理）\n");
  return 0;
}

//@fn 1 00c655ca445c9791c418d1865c4055bf79e6acee5ffce0a347fb2531f0d0feb5 #01378
static void usage(void) {
  fprintf(stderr, "hlc %s\n", FLINT_VERSION);
  fprintf(stderr, "用法: flint [-t] [-safe] [-o 输出.exe] <源文件> [源文件...]\n");
  fprintf(stderr, "  -t         只做词法分析，打印 token 流\n");
  fprintf(stderr, "  -safe      安全模式：内存所有权强制——new 结果必须由 own/share 接管\n");
  fprintf(stderr, "  -o <路径>  指定输出 exe 路径\n");
  fprintf(stderr, "  -run       编译成功后立即运行产物，hlc 返回程序自己的退出码（开发循环用）\n");
  fprintf(stderr, "  子命令 build / run：hlc build <源> → build\\<名>.exe；hlc run <源> = build 后立即运行\n");
  fprintf(stderr, "  -admin     产物内嵌 manifest（requireAdministrator）：双击即请求管理员权限（用于读 MSR 这类要提权的程序）\n");
  fprintf(stderr, "  -gui       产物为 GUI 子系统（Subsystem=2）：双击不弹控制台黑窗；默认 3=CONSOLE\n");
  fprintf(stderr, "  -stats     打印按函数的发射统计（账本：指令数/栈槽访问/调用；不改产物）\n");
  fprintf(stderr, "  -strict    严格诊断档：把五类「静默」当编译错误拦下——\n");
  fprintf(stderr, "             ① int 值传给 int* 形参（E-T1-INTTOPTR）\n");
  fprintf(stderr, "             ② 读一个从没赋过值的局部量（E-STRICT-UNINIT）\n");
  fprintf(stderr, "             ③ 地址值(64位)经 int 形参/int 返回值被截断（E-STRICT-WIDTH）\n");
  fprintf(stderr, "             ④ 常量下标越界（E-STRICT-BOUNDS）\n");
  fprintf(stderr, "             ⑤ 裸指针 '+/-' 整数用在非 1 字节元素指针上（元素宽 >1 时按字节步进"
                 "是静默错值，E-STRICT-PTRSTEP）\n");
  fprintf(stderr, "             默认关：不加这个开关，产物与从前逐字节相同。\n");
  fprintf(stderr, "  -debug     产物携带「源码行 → 机器码地址」对照：\n");
  fprintf(stderr, "  -debugmax  全量调试模式：-debug 的全部信息 + 全局变量/数据段地址：\n");
  fprintf(stderr, "  -decompile 编译并写出完整反编译视图 <输出>.dbg.fl（等价于 -debugmax 加反编译视图）：\n");
  fprintf(stderr, "             ① 标准腿 = 三个 DWARF5 节（.debug_line + 最小 CU 的 .debug_info/.debug_abbrev）\n");
  fprintf(stderr, "                → objdump --dwarf=decodedline / addr2line / gdb 直接能读；\n");
  fprintf(stderr, "             ② 私有腿 = 同源的 <输出>.tsv（补标准不提供的「字节区间 / 文件偏移 / 所属节」）；\n");
  fprintf(stderr, "             ③ 变量/帧腿 = 同源的 <输出>.dbg.json（D-1 变量位置表 + D-3 帧表：\n");
  fprintf(stderr, "                帧大小/返回地址偏移/保存寄存器/序言·尾声区间 + 局部量与形参的帧内槽位）。\n");
  fprintf(stderr, "             默认关：不加节、不写旁文件，产物与现在逐字节相同。\n");
  fprintf(stderr, "  -stamp     兼容开关；版本戳默认开启：产物内嵌 .flcstmp\n");
  fprintf(stderr, "  -stamp-json 可选：额外写 <输出>.stamp.json（产物/源码完整来源清单）\n");
  fprintf(stderr, "  多文件     多个 .fl 合并编译；源文件可用 include \"路径.fl\" 拼接（相对本文件目录）\n");
  fprintf(stderr, "  -I <目录>  追加 include 搜索目录（可重复，最多 16 个）。搜索顺序：-I 目录 → 源文件目录\n");
  fprintf(stderr, "             → <编译器目录>\\lib\\ → <编译器目录>\\..\\lib\\。编译器被挪出仓库时用它指回仓库 lib\\。\n");
  fprintf(stderr, "  --explain <码>  解释一个诊断码：原文案 + 为什么错 + 怎么改（例：hlc --explain E-GEN-5FDA）\n");
}

                                                

//@fn 1 6377154d86b1443167e6f4b649d383313939ed53b95a7217b164afa321f536b1 #01379
static bool is_punct_tok(Token *tok, char op) {
  return tok->kind == TK_PUNCT && tok->len == 1 && tok->loc[0] == op;
}
//@fn 1 e5503f19be5f24c809357ffbc3679c09b9d1fecbb3d69df9927288a04d016600 #01380
static bool is_ident_tok(Token *tok, char *s) {
  return tok->kind == TK_IDENT && (int)strlen(s) == tok->len && strncmp(tok->loc, s, tok->len) == 0;
}

                                      
//@fn 1 3064b8f0d096ec062bd14b188094b8d481c6a3c114a65fa7fa1a2e92613dbfc2 #01381
static void lst_push(Token **head, Token **tail, Token *t) {
  t->next = NULL;
  if (*head) { (*tail)->next = t; *tail = t; }
  else { *head = t; *tail = t; }
}

                           
//@fn 1 c05b831b71a09d7c39a5d0674b97299475bd3c4b86097ad08aeb7879f29be695 #01382
static char *dir_of(const char *path) {
  static char dir[1024];
  dir[0] = '\0';
  const char *slash = strrchr(path, '\\');
  const char *fslash = strrchr(path, '/');
  const char *last = (slash && fslash) ? (slash > fslash ? slash : fslash)
                 : (slash ? slash : fslash);
  if (!last) return dir;                        
  size_t n = (size_t)(last - path) + 1;
  if (n >= sizeof(dir)) n = sizeof(dir) - 1;
  memcpy(dir, path, n);
  dir[n] = '\0';
  return dir;
}

                         
//@fn 1 aff98958a662c0c89419b291c13e9b137d498a08a08cad9936a43d0e38cd5b7b #01383
static char *cat_path(const char *dir, const char *name) {
  size_t dl = strlen(dir), nl = strlen(name);
  char *out = malloc(dl + 1 + nl + 1);
  memcpy(out, dir, dl);
  size_t o = dl;
  if (dl > 0 && out[dl - 1] != '\\' && out[dl - 1] != '/') out[o++] = '\\';
  memcpy(out + o, name, nl);
  out[o + nl] = '\0';
  return out;
}

                                         
                                                            
                                                                      
static char *compiler_dir = NULL;                                  

                                                 
                                                                
                                                                      
                                                               
                                                            
                                                                
                                    
                                               
                                                   
#define MAX_INC_DIRS 16
static char *g_inc_dirs[MAX_INC_DIRS];
static int   g_inc_n = 0;
                                                          
static char g_inc_tried[1400];

//@fn 1 ef738429ba6a3e8dd22040aea28babdf9142afc1174a38dcd329e60c1795b1e9 #01384
static bool file_exists(const char *p) {
  FILE *fp = fopen(p, "rb");
  if (!fp) return false;
  fclose(fp);
  return true;
}

                                                  
                                                                             
                                                                       
                                                 
                                                          
                                                              
//@fn 1 1c272c6e139cd4312dc1975ce33d4b6f08dbe688a980960423e4c06b2b5ebbd7 #01385
static char *resolve_include(const char *dir, const char *name) {
  char buf[1024];
  char *p1;
  int i;
  g_inc_tried[0] = 0;
  for (i = 0; i < g_inc_n; i++) {
    const char *d = g_inc_dirs[i];
    size_t dl = strlen(d);
    snprintf(buf, sizeof(buf), "%s%s%s", d, (dl > 0 && (d[dl - 1] == '\\' || d[dl - 1] == '/')) ? "" : "\\", name);
    if (strlen(g_inc_tried) + strlen(buf) + 8 < sizeof(g_inc_tried)) { strcat(g_inc_tried, " -I:"); strcat(g_inc_tried, buf); }
    if (file_exists(buf)) return strdup(buf);
  }
  p1 = cat_path(dir, name);
  if (strlen(g_inc_tried) + strlen(p1) + 12 < sizeof(g_inc_tried)) { strcat(g_inc_tried, " src:"); strcat(g_inc_tried, p1); }
  if (file_exists(p1)) return p1;
  if (compiler_dir) {
    snprintf(buf, sizeof(buf), "%slib\\%s", compiler_dir, name);
    if (strlen(g_inc_tried) + strlen(buf) + 12 < sizeof(g_inc_tried)) { strcat(g_inc_tried, " exelib:"); strcat(g_inc_tried, buf); }
    if (file_exists(buf)) return strdup(buf);
    snprintf(buf, sizeof(buf), "%s..\\lib\\%s", compiler_dir, name);
    if (strlen(g_inc_tried) + strlen(buf) + 14 < sizeof(g_inc_tried)) { strcat(g_inc_tried, " exe..lib:"); strcat(g_inc_tried, buf); }
    if (file_exists(buf)) return strdup(buf);
  }
  return p1;
}

                                       
                                               
                                                              
//@fn 1 33c2a28569a11c017da2d9ba2650c514e4817b0ae5d5614997e966256eadebe7 #01386
static char *canon_path(const char *p) {
  char buf[1024];
  if (_fullpath(buf, p, sizeof(buf)) == NULL) return strdup(p);
  return strdup(buf);
}
                                           
//@fn 1 f8b32431af148e1db888463d3ea904a021382cae4b0f418c40cadf99d223bf51 #01387
static int path_eq(const char *a, const char *b) {
  while (*a && *b) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
    if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
    if (ca != cb) return 0;
    a++; b++;
  }
  return *a == *b;
}

                                     
//@fn 1 7147912839e4fb7a029241b34784857a88ec421bc1d58fb24d2808963f546c86 #01388
static bool is_include_dir(Token *t) {
  if (is_ident_tok(t, "include") && t->next && t->next->kind == TK_STR) return true;
  if (is_ident_tok(t, "import") && t->next
      && (t->next->kind == TK_STR || t->next->kind == TK_IDENT))
    return true;
  return false;
}
                                                                      
                                                                  
                                                              
                                                               
                                                                 
                                                                               
                                                     
                                      
//@fn 1 edeaadfb54d731798cbf159f0d4d58f53a72ada3185f2053004ec211b2ab5b40 #01389
static bool is_api_decl_start(Token *t) {
  return is_ident_tok(t, "api") && t->next
      && (t->next->kind == TK_IDENT || t->next->kind == TK_STR);
}

                                                                    
                                                            
                                                                            
                                                        
                                                  
                                                               
                                                                       
                                                                 
                                                             
                                                                    
                                                                           
static const char *LIB_HEAD_SRC =                                                  
  "api kernel32 ptr GetStdHandle(int);\n"
  "api kernel32 int WriteFile(int, int, int, int, int);\n"
  "int _flint_out_bytes(char *s, int len) {\n";
static const char *LIB_SINK_HOOK_SRC =
  "  if (_flint_sink == 1) {\n"
  "    if (_flint_pending == 0) { _flint_bufovf = 1; return 0; }\n"                                         
  "    return _flint_bufput(s, len);\n"
  "  }\n";
static const char *LIB_TAIL_SRC =
  "  int *h = GetStdHandle(-11);\n"
  "  if (h == 0) { return 0; }\n"
  "  int w = 0;\n"
  "  return WriteFile(h, s, len, &w, 0);\n"
  "}\n"
  "int _flint_out_str(char *s) {\n"
  "  int n = 0;\n"
  "  while (s[n] != 0) { n = n + 1; }\n"
  "  return _flint_out_bytes(s, n);\n"
  "}\n"
                                                                        
                                                                                  
                                                                              
                                                        
  "int _flint_out_int(int n) {\n"
  "  char tmp[12];\n"
  "  char out[12];\n"
  "  int i = 0;\n"
  "  int j = 0;\n"
  "  int neg = 0;\n"
  "  if (n < 0) { neg = 1; }\n"                          
  "  if (n == 0) { tmp[0] = '0'; i = 1; }\n"
  "  while (n != 0) { int d = n % 10; if (d < 0) { d = 0 - d; } tmp[i] = '0' + d; n = n / 10; i = i + 1; }\n"
  "  if (neg != 0) { out[0] = '-'; j = 1; }\n"
  "  while (i > 0) { i = i - 1; out[j] = tmp[i]; j = j + 1; }\n"
  "  return _flint_out_bytes(out, j);\n"
  "}\n"
  "int _flint_out_char(int c) {\n"
  "  char b[1];\n"
  "  b[0] = c;\n"
  "  return _flint_out_bytes(b, 1);\n"
  "}\n"
                                                                             
                                                                
                                                  
                                                                                    
                                                                              
  "int _flint_out_dbl(double v) {\n"
  "  if (v != v) { return _flint_out_str(\"<dbl-nan>\"); }\n"
  "  if (v > 2147483000.0 || v < -2147483000.0) { return _flint_out_str(\"<dbl-out-of-range>\"); }\n"
  "  if (v < 0.0) { _flint_out_char('-'); v = 0.0 - v; }\n"
  "  v = v + 0.0000005;\n"
  "  int ip = to_int(v);\n"
  "  double d = ip;\n"
  "  double frac = v - d;\n"
  "  _flint_out_int(ip);\n"
  "  _flint_out_char('.');\n"
  "  int i = 0;\n"
  "  while (i < 6) {\n"
  "    frac = frac * 10.0;\n"
  "    int dig = to_int(frac);\n"
  "    if (dig > 9) { dig = 9; }\n"
  "    _flint_out_char('0' + dig);\n"
  "    frac = frac - dig;\n"
  "    i = i + 1;\n"
  "  }\n"
  "  return 0;\n"
  "}\n";

                                                 
                                   
                                     
                                                                  
                                                               
                                                            
                                                                  
                                                     
static const char *LIB_I64_OUT_SRC =
  "int _flint_out_i64(int_64 n) {\n"
  "  char tmp[24];\n"
  "  char out[24];\n"
  "  int i = 0;\n"
  "  int j = 0;\n"
  "  int neg = 0;\n"
  "  if (n < 0) { neg = 1; }\n"                                            
  "  if (n == 0) { tmp[0] = '0'; i = 1; }\n"
  "  while (n != 0) {\n"
  "    int d = to_int32(n % 10);\n"                                          
  "    if (d < 0) { d = 0 - d; }\n"                                    
  "    tmp[i] = '0' + d;\n"
  "    n = n / 10;\n"                                                     
  "    i = i + 1;\n"
  "  }\n"
  "  if (neg != 0) { out[0] = '-'; j = 1; }\n"
  "  while (i > 0) { i = i - 1; out[j] = tmp[i]; j = j + 1; }\n"
  "  return _flint_out_bytes(out, j);\n"
  "}\n";
                                                                             
static const char *LIB_I64_STR_SRC =
  "int _flint_str_put_i64(int_64 n) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_i64(n);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n";

                                                 
                                                               
                                                                 
                                                     
                                                      
static const char *LIB_U32_OUT_SRC =
  "int _flint_out_u32(uint_32 n) {\n"
  "  char tmp[12];\n"
  "  char out[12];\n"
  "  int i = 0;\n"
  "  int j = 0;\n"
  "  if (n == 0) { tmp[0] = '0'; i = 1; }\n"
  "  while (n != 0) {\n"
  "    int d = n % 10;\n"                                                       
  "    tmp[i] = '0' + d;\n"
  "    n = n / 10;\n"                                             
  "    i = i + 1;\n"
  "  }\n"
  "  while (i > 0) { i = i - 1; out[j] = tmp[i]; j = j + 1; }\n"
  "  return _flint_out_bytes(out, j);\n"
  "}\n";
static const char *LIB_U64_OUT_SRC =
  "int _flint_out_u64(uint_64 n) {\n"
  "  char tmp[24];\n"
  "  char out[24];\n"
  "  int i = 0;\n"
  "  int j = 0;\n"
  "  if (n == 0) { tmp[0] = '0'; i = 1; }\n"
  "  while (n != 0) {\n"
  "    int d = (int)(n % 10);\n"                                                  
  "    tmp[i] = '0' + d;\n"
  "    n = n / 10;\n"                                                                        
  "    i = i + 1;\n"
  "  }\n"
  "  while (i > 0) { i = i - 1; out[j] = tmp[i]; j = j + 1; }\n"
  "  return _flint_out_bytes(out, j);\n"
  "}\n";
static const char *LIB_U32_STR_SRC =
  "int _flint_str_put_u32(uint_32 n) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_u32(n);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n";
static const char *LIB_U64_STR_SRC =
  "int _flint_str_put_u64(uint_64 n) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_u64(n);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n";

                                                   
                                                      
                                                                 
static const char *LIB_STR_GLOBALS_SRC =
  "int _flint_sink = 0;\n"                                        
  "int _flint_pending = 0;\n"                                               
  "int _flint_buflen = 0;\n"                            
  "int _flint_bufovf = 0;\n"                                                     
  "int _flint_nest = 0;\n"                                                 
  "char _flint_buf[" FLINT_STRBUF_CAP_S "];\n";

                             
                                                                           
                                                           
                                                           
                                                                         
                                                             
                                                               
                                                               
                                                                       
                                                                   
                        
                                                          
                                                           
static const char *LIB_STR_SRC =
  "int _flint_bufput(char *s, int len) {\n"
  "  int i = 0;\n"
  "  while (i < len) {\n"
  "    if (_flint_buflen >= " FLINT_STRBUF_CAP_S " - 1) { _flint_bufovf = 1; _flint_buf[_flint_buflen] = 0; return 0; }\n"
  "    _flint_buf[_flint_buflen] = s[i];\n"
  "    _flint_buflen = _flint_buflen + 1;\n"
  "    i = i + 1;\n"
  "  }\n"
  "  _flint_buf[_flint_buflen] = 0;\n"
  "  return 0;\n"
  "}\n"
  "char *_flint_str_begin() {\n"
  "  if (_flint_sink == 1) { _flint_bufovf = 1; _flint_nest = _flint_nest + 1; return 0; }\n"
  "  _flint_sink = 1;\n"
  "  _flint_pending = 0;\n"
  "  _flint_buflen = 0;\n"
  "  _flint_bufovf = 0;\n"
  "  _flint_buf[0] = 0;\n"
  "  return _flint_buf;\n"
  "}\n"
                                                      
                                                        
                                                          
                                                              
                                                    
                                                      
  "char *_flint_str_end_to(char *dst, int cap) {\n"
  "  char *r = _flint_str_end();\n"
  "  int i = 0;\n"
  "  if (dst == 0) { return 0; }\n"
  "  if (cap < 1) { return 0; }\n"
  "  if (r == 0) { dst[0] = 0; return 0; }\n"
  "  while (i < _flint_buflen) {\n"
  "    if (i >= cap - 1) { dst[0] = 0; return 0; }\n"
  "    dst[i] = _flint_buf[i];\n"
  "    i = i + 1;\n"
  "  }\n"
  "  dst[i] = 0;\n"
  "  return dst;\n"
  "}\n"
  "char *_flint_str_end() {\n"
  "  if (_flint_nest > 0) { _flint_nest = _flint_nest - 1; return 0; }\n"
  "  _flint_sink = 0;\n"
  "  _flint_pending = 0;\n"
  "  if (_flint_bufovf != 0) { return 0; }\n"
  "  return _flint_buf;\n"
  "}\n"
  "int _flint_str_put_str(char *s) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  if (s == 0) { _flint_bufovf = 1; return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_str(s);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n"
  "int _flint_str_put_char(int c) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_char(c);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n"
  "int _flint_str_put_int(int n) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_int(n);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n"
  "int _flint_str_put_dbl(double v) {\n"
  "  if (_flint_nest > 0) { return 0; }\n"
  "  _flint_pending = _flint_pending + 1;\n"
  "  _flint_out_dbl(v);\n"
  "  _flint_pending = _flint_pending - 1;\n"
  "  return 0;\n"
  "}\n";

                                                                 
                                                                   
                                           
                                                    
//@fn 1 1b4383cb8b99d7fcd2acb0a7b9c2d36c075473b90cf2bda9b6510d7f772a2c27 #01390
static char *lib_src_build(bool with_str, bool with_i64, bool with_u32, bool with_u64) {
  const char *g = with_str ? LIB_STR_GLOBALS_SRC : "";
  const char *h = with_str ? LIB_SINK_HOOK_SRC : "";
  const char *e = with_str ? LIB_STR_SRC : "";
  const char *i64 = with_i64 ? LIB_I64_OUT_SRC : "";
  const char *i64s = (with_i64 && with_str) ? LIB_I64_STR_SRC : "";
  const char *u32 = with_u32 ? LIB_U32_OUT_SRC : "";
  const char *u32s = (with_u32 && with_str) ? LIB_U32_STR_SRC : "";
  const char *u64 = with_u64 ? LIB_U64_OUT_SRC : "";
  const char *u64s = (with_u64 && with_str) ? LIB_U64_STR_SRC : "";
  size_t n = strlen(g) + strlen(LIB_HEAD_SRC) + strlen(h) + strlen(LIB_TAIL_SRC) + strlen(e)
           + strlen(i64) + strlen(i64s) + strlen(u32) + strlen(u32s) + strlen(u64) + strlen(u64s) + 1;
  char *s = malloc(n);
  snprintf(s, n, "%s%s%s%s%s%s%s%s%s%s%s", g, LIB_HEAD_SRC, h, LIB_TAIL_SRC, e, i64, i64s,
           u32, u32s, u64, u64s);
  return s;
}

                                                        
//@fn 1 f861a4c38d5a9979b518d28781f73d4eec1fbdce017204bb1426b588b9119aa9 #01391
static bool uses_print(Token *head) {
  for (Token *t = head; t->kind != TK_EOF; t = t->next) {
    if (is_ident_tok(t, "print") && t->next && is_punct_tok(t->next, '(')
        && t->next->next && is_punct_tok(t->next->next, '['))
      return true;
  }
  return false;
}

                                                 
//@fn 1 4f0703a323532377d7c064a7005d1e9b13288c854a7c3e89a6e8c6bbc17a2d87 #01392
static bool uses_str(Token *head) {
  for (Token *t = head; t->kind != TK_EOF; t = t->next) {
    if (is_ident_tok(t, "str") && t->next && is_punct_tok(t->next, '(')
        && t->next->next && is_punct_tok(t->next->next, '['))
      return true;
                                                                       
    if (is_ident_tok(t, "str_into") && t->next && is_punct_tok(t->next, '('))
      return true;
  }
  return false;
}

                                                 
                                                    
                                                        
//@fn 1 65e78f2ebf82110d086919f4844e9528d12bbab6a55e99a2dc1b5242178e9491 #01393
static bool uses_int64(Token *head) {
  for (Token *t = head; t->kind != TK_EOF; t = t->next) {
    if (t->kind == TK_NUM64) return true;
    if (is_ident_tok(t, "int_64")) return true;
  }
  return false;
}
                                        
                                                                  
                                                         
//@fn 1 ff6cd5db3450aa646a238687c3e88b0f6d1241b206e730bca42ab3f607d8a894 #01394
static bool uses_uint32(Token *head) {
  for (Token *t = head; t->kind != TK_EOF; t = t->next)
    if (is_ident_tok(t, "uint_8") || is_ident_tok(t, "uint_32")) return true;
  return false;
}
//@fn 1 ad3aeb43deb28565412809f3339239b0d28dffbf98ca9d8031186f83c730c12f #01395
static bool uses_uint64(Token *head) {
  for (Token *t = head; t->kind != TK_EOF; t = t->next)
    if (is_ident_tok(t, "uint_64")) return true;
  return false;
}

                                    
                                                                   
                                    
//@fn 1 7751f6693829f3fc523daa6bbd10aea5d07574b3e85853fa0e91caa583cac0c5 #01396
static Token *inject_print_lib(Token *head, bool with_str, bool with_i64, bool with_u32, bool with_u64) {
  Token *lib = tokenize(lib_src_build(with_str, with_i64, with_u32, with_u64),
                        with_str ? "<builtin print+str>" : "<builtin print>");
  Token *tail = lib;
  while (tail->next->kind != TK_EOF) tail = tail->next;                     
  tail->next = head;                                  
  return lib;
}

                                             
typedef struct { char *paths[64]; int n; char *seen[128]; int nseen; } IncStack;

                                                    
                                              
//@fn 1 49b81ed994784500a760958e4b5306fb16a2f6dcc244b1344de5db9bfc6942af #01397
static Token *expand_includes(Token *head, const char *path, IncStack *st, int depth) {
  if (depth > 32)
    error("include 嵌套超过 32 层（疑似循环 include）");
  Token *out = NULL, *out_tail = NULL;

  Token *t = head;
  while (t->kind != TK_EOF) {
    if (is_include_dir(t)) {
      Token *strtok = t->next;
      char *name;
      if (strtok->kind == TK_STR) {
        name = malloc((size_t)strtok->slen + 1);
        memcpy(name, strtok->sval, (size_t)strtok->slen);
        name[strtok->slen] = '\0';
      } else {
        name = malloc((size_t)strtok->len + 4);
        memcpy(name, strtok->loc, (size_t)strtok->len);
        memcpy(name + strtok->len, ".fl", 4);
      }
      Token *after = strtok->next;
      if (after && is_punct_tok(after, ';')) after = after->next;
      char *inc_path = resolve_include(dir_of(path), name);                         
      char *cpath = canon_path(inc_path);                              

      for (int i = 0; i < st->n; i++)
        if (path_eq(st->paths[i], cpath))
          error_at(t->loc, "include 循环引用: %s", inc_path);

                                                            
      int dup = 0;
      for (int i = 0; i < st->nseen; i++)
        if (path_eq(st->seen[i], cpath)) { dup = 1; break; }
      if (dup) { t = after; continue; }

      char *src = read_file(inc_path);
      if (!src) error_at(t->loc, "include 文件不存在: %s（已试:%s；用 -I <目录> 追加库目录）", inc_path,
                         g_inc_tried[0] ? g_inc_tried : " 无");
      Token *inc = tokenize(src, inc_path);                               
      if (st->nseen < 128) st->seen[st->nseen++] = cpath;
      st->paths[st->n++] = cpath;
      Token *exp = expand_includes(inc, inc_path, st, depth + 1);
      st->n--;

                              
      for (Token *q = exp; q; ) {
        Token *nxt = q->next;
        lst_push(&out, &out_tail, q);
        q = nxt;
      }

      t = after;                              
      continue;
    }
    Token *nxt = t->next;
    lst_push(&out, &out_tail, t);
    t = nxt;
  }
  return out;
}

                                               
//@fn 1 162f6077ed44c753d89660e480f123e17e67de2b37f3d9927cda75e61cc33bd4 #01398
static Token *load_unit(const char *path, IncStack *st) {
  char *src = read_file((char *)path);
  if (!src) error("hlc: 无法打开文件 %s", path);
  Token *tok = tokenize(src, (char *)path);

                                                   
  Token *eof = tok;
  while (eof->kind != TK_EOF) eof = eof->next;

                                                  
  st->paths[st->n++] = canon_path(path);
  Token *exp = expand_includes(tok, path, st, 0);
  st->n--;
  if (!exp) return eof;                            
  Token *tail = exp;
  while (tail->next) tail = tail->next;
  tail->next = eof;
  return exp;
}

                                        
                                                   
                                       
//@fn 1 f7aefa32b8ccb9f7524420e416ce57093816becaa08a56e1c6de8a8b80f0dfdb #01399
static Token *hoist_apis(Token *head) {
  Token *api = NULL, *api_tail = NULL;
  Token *oth = NULL, *oth_tail = NULL;

                                
  Token *eof = head;
  while (eof->kind != TK_EOF) eof = eof->next;

  Token *t = head;
  while (t->kind != TK_EOF) {
    if (is_api_decl_start(t)) {
                                                  
      Token *e = t;
      while (e->kind != TK_EOF && !is_punct_tok(e, ';')) e = e->next;
      if (e->kind == TK_EOF) {
        Token *nxt = t->next;
        lst_push(&oth, &oth_tail, t);
        t = nxt;
        continue;
      }
      while (true) {
        Token *nxt = t->next;                                
        lst_push(&api, &api_tail, t);
        if (t == e) { t = nxt; break; }
        t = nxt;
      }
      continue;
    }
    Token *nxt = t->next;
    lst_push(&oth, &oth_tail, t);
    t = nxt;
  }
                             
  if (oth_tail) lst_push(&oth, &oth_tail, eof);
  else lst_push(&api, &api_tail, eof);
  if (api_tail) { api_tail->next = oth; return api; }
  return oth;
}

//@fn 1 ea7f41c98d9851a5c77ba0a088a18b8419a1fa37a85a61c5c5ba12cd72d974e8 #01400
int main(int argc, char **argv) {
  if (argc < 2) { usage(); return 1; }
  if (strcmp(argv[1], "--explain") == 0) {
    if (argc < 3) { fprintf(stderr, "用法: hlc --explain <诊断码>（例：hlc --explain E-GEN-5FDA）\n"); return 1; }
    return explain_diag(argv[2]);
  }
                                                     
  if (atoi(FLINT_STRBUF_CAP_S) != FLINT_STRBUF_CAP) {
    fprintf(stderr, "hlc: 内部错误：FLINT_STRBUF_CAP(%d) 与 FLINT_STRBUF_CAP_S(\"%s\") 不同步\n",
            FLINT_STRBUF_CAP, FLINT_STRBUF_CAP_S);
    return 1;
  }

  bool tok_only = false;
  bool mode_safe = false;
  bool want_admin = false;                                                  
  bool want_gui = false;                                                        
  bool want_debug = false;
  bool want_debug_max = false;
  bool want_decompile = false;                                              
  bool want_stats = false;                                          
  bool want_run = false;                                        
  bool want_stamp = true;
  bool want_stamp_json = false;
  char *files[32];
  int nfiles = 0;
  char *out_path = NULL;

                                                                  
                                                         
  bool sub_build = false, sub_run = false;
  int first_arg = 1;
  if (argc >= 3 && (strcmp(argv[1], "build") == 0 || strcmp(argv[1], "run") == 0)) {
    sub_build = true;
    sub_run = (strcmp(argv[1], "run") == 0);
    first_arg = 2;
  }

  for (int i = first_arg; i < argc; i++) {
    if (strcmp(argv[i], "-t") == 0) tok_only = true;
    else if (strcmp(argv[i], "-safe") == 0) mode_safe = true;
    else if (strcmp(argv[i], "-admin") == 0) want_admin = true;
    else if (strcmp(argv[i], "-gui") == 0) want_gui = true;
    else if (strcmp(argv[i], "-debug") == 0) want_debug = true;
    else if (strcmp(argv[i], "-debugmax") == 0 || strcmp(argv[i], "-debug-full") == 0) {
      want_debug = true;
      want_debug_max = true;
    }
    else if (strcmp(argv[i], "-decompile") == 0) {
      want_debug = true;
      want_debug_max = true;
      want_decompile = true;
    }
    else if (strcmp(argv[i], "-stats") == 0) { want_stats = true; flint_stats = true; }
    else if (strcmp(argv[i], "-run") == 0) want_run = true;
    else if (strcmp(argv[i], "-stamp") == 0) want_stamp = true;
    else if (strcmp(argv[i], "-stamp-json") == 0) { want_stamp = true; want_stamp_json = true; }
                                                            
    else if (strcmp(argv[i], "-strict") == 0) flint_strict = true;
    else if (strcmp(argv[i], "-mode") == 0 && i + 1 < argc) {
      if (strcmp(argv[++i], "safe") == 0) mode_safe = true;
      else { fprintf(stderr, "hlc: 未知模式 %s（v0.9 支持 safe）\n", argv[i]); return 1; }
    }
    else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out_path = argv[++i];
    else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) { usage(); return 0; }
    else if (strcmp(argv[i], "-I") == 0 && i + 1 < argc) {
      if (g_inc_n >= MAX_INC_DIRS) { fprintf(stderr, "hlc: -I 目录最多 %d 个\n", MAX_INC_DIRS); return 1; }
      g_inc_dirs[g_inc_n++] = argv[++i];
    }
    else if (strncmp(argv[i], "-I", 2) == 0 && argv[i][2] != '\0') {
      if (g_inc_n >= MAX_INC_DIRS) { fprintf(stderr, "hlc: -I 目录最多 %d 个\n", MAX_INC_DIRS); return 1; }
      g_inc_dirs[g_inc_n++] = argv[i] + 2;                 
    }
    else {
      if (nfiles >= 32) { fprintf(stderr, "hlc: 源文件最多 32 个\n"); return 1; }
      files[nfiles++] = argv[i];
    }
  }
  if (nfiles == 0) { usage(); return 1; }
  stamp_set_enabled(want_stamp);
  stamp_set_sidecar(want_stamp_json ? 1 : 0);

                                                       
  compiler_dir = strdup(dir_of(argv[0]));

                                                    
  IncStack incst = { {0}, 0 };
  Token *all = NULL, *all_tail = NULL;
  Token *last_eof = NULL;
  for (int i = 0; i < nfiles; i++) {
    Token *unit = load_unit(files[i], &incst);
    Token *q = unit;
    while (q->kind != TK_EOF) {
      Token *nxt = q->next;
      lst_push(&all, &all_tail, q);
      q = nxt;
    }
    last_eof = q;                                   
  }
  if (all_tail) { all_tail->next = last_eof; all = all ? all : last_eof; }
  else all = last_eof;

                                                      
                                                                          
                                                            
                                                      
  if (uses_print(all) || uses_str(all))
    all = inject_print_lib(all, uses_str(all), uses_int64(all), uses_uint32(all), uses_uint64(all));

                                  
  all = hoist_apis(all);

  if (tok_only) { print_tokens(all); return 0; }


                                           
  flint_safe_mode = mode_safe;
                                                                       
  flint_debug_info = want_debug;
                                                  
  slotmap_set_no_regs(want_debug ? 1 : 0);
  Program prog = parse(all);

                                        
                                              
                                                 
                                                    
  if (g_err_count > 0) return 1;

                             
  GenResult gen = codegen_main(prog);

                                                  
  gen.want_admin = want_admin ? 1 : 0;
  gen.want_gui = want_gui ? 1 : 0;                                                  
  gen.want_debug = want_debug ? 1 : 0;                                         
  gen.want_stamp = want_stamp ? 1 : 0;

                              
                                                 
  char *err = NULL;
  Buf exe;
  if (pe_build(&gen, &exe, &err) != 0) {
    fprintf(stderr, "hlc: PE 打包失败: %s\n", err ? err : "未知原因");
    return 1;
  }

  char *out = out_path ? out_path
                       : (sub_build ? build_out_path(files[0]) : default_out(files[0]));
  if (!write_file(out, exe.data, exe.len)) {
    fprintf(stderr, "hlc: 无法写入 %s\n", out);
    return 1;
  }
  if (!stamp_write(out, exe.data, exe.len, argc, argv)) {
    fprintf(stderr, "hlc: 写入版本戳旁文件失败 %s.stamp.json\n", out);
    return 1;
  }
  if (want_stamp) {
    if (want_stamp_json) printf("   版本戳 → %s.stamp.json（内嵌 .flcstmp）\n", out);
    else printf("   版本戳 → 内嵌 .flcstmp\n");
  }

                                                      
                                                        
  if (want_stats) flint_stats_dump();
  if (want_debug) {
                                                                
    uint32_t text_raw = pe_headers_size(pe_nsec_all(gen.data_size > 0 ? 1 : 0,
                                                    gen.want_admin != 0, gen.want_debug != 0,
                                                    gen.want_stamp != 0));
    Buf tsv;
    char tpath[2048];
    snprintf(tpath, sizeof(tpath), "%s.tsv", out);
    debug_build_tsv(&gen, FLINT_TEXT_RVA, text_raw, out, &tsv);
    if (!write_file(tpath, tsv.data, tsv.len)) {
      fprintf(stderr, "hlc: 无法写入 %s\n", tpath);
      return 1;
    }
    printf("   行对照表 → %s （%zu 条语句记录）\n", tpath, gen.ndbg_rows);

                                                                 
                                                                
                                                           
    Buf map;
    char mpath[2048];
    snprintf(mpath, sizeof(mpath), "%s.dbg.json", out);
    debug_build_map(&gen, FLINT_TEXT_RVA, text_raw, gen.data_rva, want_debug_max ? 1 : 0, out, &map);
    if (!write_file(mpath, map.data, map.len)) {
      fprintf(stderr, "hlc: 无法写入 %s\n", mpath);
      return 1;
    }
    printf("   变量/帧表 → %s （%d 个函数）\n", mpath, gen.ndbg_funcs);
  }
  if (want_decompile) {
    char dpath[2048];
    snprintf(dpath, sizeof(dpath), "%s.dbg.fl", out);
    if (!decompile_write(&prog, &gen, dpath, out)) {
      fprintf(stderr, "hlc: 无法写出反编译视图 %s\n", dpath);
      return 1;
    }
    printf("   反编译视图 → %s\n", dpath);
  }

  printf("✅");
  for (int i = 0; i < nfiles; i++) printf(" %s", files[i]);
  printf(" → %s （%zu 字节，纯自产机器码 PE，未借汇编器/链接器）\n", out, exe.len);
  if (want_run || sub_run) {
    int rc = run_program(out);
    if (rc < 0) return 1;
    printf("▶ %s 退出码 %d\n", out, rc);
    return rc;
  }
  return 0;
}
