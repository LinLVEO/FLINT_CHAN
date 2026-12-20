                                                
                 
                                                         
                                  
           
                                         
                                                   
                                         
                                               
                                                     
                                                                    
  
                                                                         
                          
                                                                                        

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>                                              

#include "flint.h"
#include "slotmap.h"                                            

                                                                    
                                                  
                                                    
                                                        
                                                              
static int g_rspm;
                                                              
bool flint_debug_info = false;

                                                                     
                                                          
bool flint_stats = false;
static unsigned long g_st_ins = 0, g_st_slot = 0, g_st_wvar = 0, g_st_call = 0, g_st_bytes = 0;
//@fn 1 a4c54cadf23a7899f82290ea2b4f56a96776ca7241d9e5a5fa36682bb6953323 #01096
static void st_ins(void)  { if (flint_stats) g_st_ins++; }
//@fn 1 5cb42bcdf3d448157eec96e4b44af0b9205add1ebf8905c7ed0b151626708cee #01097
static void st_slot(int off, int wide) { if (!flint_stats) return; g_st_slot++; if (wide) g_st_wvar++; (void)off; }
//@fn 1 12dece914c4ef8d52dddf068040f319b4bbb11a43a7bafeb80cab61a30963541 #01098
static void st_call(void) { if (flint_stats) g_st_call++; }

                                                               
                                                      
//@fn 1 3938bb94eb4c67d85c57358ddf8b0e0e539e0ab30bb80c5970e4e88739935b7b #01099
void slotmap_stats_access(int off, int wide, int insns) {
  if (insns <= 0) return;
  st_slot(off, wide);
  st_ins();
}

typedef struct {
  const char *name;
  unsigned long ins, slot, wvar, call, bjmp, bytes;
  SlotSummary sl;                                           
} FuncStat;
static FuncStat *g_fn_stats = NULL;
static int g_fn_stats_n = 0, g_fn_stats_cap = 0;

//@fn 1 26f454ee3c2c0e30bad1abfcdcf474846ae52372981053904a0d7a7cab704c05 #01100
void flint_stats_func_begin(const char *name) {
  if (!flint_stats) return;
  if (g_fn_stats_n == g_fn_stats_cap) {
    int cap = g_fn_stats_cap ? g_fn_stats_cap * 2 : 64;
    FuncStat *p = realloc(g_fn_stats, (size_t)cap * sizeof(FuncStat));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    g_fn_stats = p; g_fn_stats_cap = cap;
  }
  FuncStat *f = &g_fn_stats[g_fn_stats_n++];
  f->name = name; f->ins = 0; f->slot = 0; f->wvar = 0; f->call = 0; f->bjmp = 0; f->bytes = 0;
  g_st_ins = 0; g_st_slot = 0; g_st_wvar = 0; g_st_call = 0; g_st_bytes = 0;
}
//@fn 1 817cd6f172c28eb4c6ec39d0eb4fdcd26636a674ed9361b5e4b43e9121fdf402 #01101
void flint_stats_func_end(size_t npc_bytes) {
  if (!flint_stats || g_fn_stats_n == 0) return;
  FuncStat *f = &g_fn_stats[g_fn_stats_n - 1];
  f->ins = g_st_ins; f->slot = g_st_slot; f->wvar = g_st_wvar;
  f->call = g_st_call; f->bjmp = 0; f->bytes = (unsigned long)npc_bytes;
  slotmap_summary(&f->sl);                             
}
//@fn 1 59b9828be4d0ac1949090a0bc43af9805daa6fab7f44530ab526441bd13ae830 #01102
void flint_stats_dump(void) {
  if (!flint_stats) return;
  printf("\n===== FLINT 发射统计（-stats；按函数）=====\n");
  printf("%-24s %8s %8s %8s %8s %9s\n", "function", "insns", "slots", "of-64b", "calls", "bytes");
  unsigned long ti = 0, ts = 0, tc = 0, tb = 0;
  for (int i = 0; i < g_fn_stats_n; i++) {
    FuncStat *f = &g_fn_stats[i];
    printf("%-24s %8lu %8lu %8lu %8lu %9lu\n", f->name ? f->name : "?", f->ins, f->slot, f->wvar, f->call, f->bytes);
    ti += f->ins; ts += f->slot; tc += f->call; tb += f->bytes;
  }
  printf("%-24s %8lu %8lu %8s %8lu %9lu\n", "TOTAL", ti, ts, "-", tc, tb);
  if (ti > 0) printf("栈槽访问占比 = %lu / %lu = %.1f%%\n", ts, ti, 100.0 * (double)ts / (double)ti);

                                                                   
  printf("\n----- 槽表（M2 位置表 + M3 基本块；映射层记录，本版全 MEM）-----\n");
  printf("%-24s %6s %6s %7s %6s %6s %8s %6s %6s %7s %7s %7s %6s %8s\n",
         "function", "slots", "取址", "跨调用", "跨块", "托管", "数组/结构", "参数", "暂存",
         "候选(单块)", "候选(分块)", "基本块", "边界", "寄存器槽");
  long t_sl = 0, t_ad = 0, t_cc = 0, t_mb = 0, t_mg = 0, t_ag = 0, t_pa = 0, t_sc = 0;
  long t_cd = 0, t_cb = 0, t_rg = 0, t_re = 0, t_sp = 0;
  long t_bb = 0, t_bc[BB_REASON_N];
  for (int r = 0; r < BB_REASON_N; r++) t_bc[r] = 0;
  for (int i = 0; i < g_fn_stats_n; i++) {
    FuncStat *f = &g_fn_stats[i];
    int bound = 0;
    for (int r = 0; r < BB_REASON_N; r++) bound += f->sl.bb_reasons[r];
    printf("%-24s %6d %6d %7d %6d %6d %8d %6d %6d %7d %7d %7d %6d %8d%s\n", f->name ? f->name : "?",
           f->sl.slots, f->sl.addressed, f->sl.crosscall, f->sl.multibb, f->sl.managed, f->sl.aggregate,
           f->sl.param, f->sl.scratch, f->sl.candidates, f->sl.cand_block, f->sl.bb, bound, f->sl.reg_slots,
           f->sl.has_call ? "   <- 有调用（M5 ② 起也分配寄存器）" : "");
    t_sl += f->sl.slots; t_ad += f->sl.addressed; t_cc += f->sl.crosscall; t_mb += f->sl.multibb;
    t_mg += f->sl.managed; t_ag += f->sl.aggregate; t_pa += f->sl.param; t_sc += f->sl.scratch;
    t_cd += f->sl.candidates; t_cb += f->sl.cand_block; t_bb += f->sl.bb; t_rg += f->sl.reg_slots;
    t_re += f->sl.reloads; t_sp += f->sl.spills;
    for (int r = 0; r < BB_REASON_N; r++) t_bc[r] += f->sl.bb_reasons[r];
  }
  printf("%-24s %6ld %6ld %7ld %6ld %6ld %8ld %6ld %6ld %7ld %7ld %7ld %6ld %8ld\n",
         "TOTAL", t_sl, t_ad, t_cc, t_mb, t_mg, t_ag, t_pa, t_sc, t_cd, t_cb, t_bb,
         t_bc[BB_LABEL] + t_bc[BB_JMP] + t_bc[BB_JCC] + t_bc[BB_CALL], t_rg);
  printf("边界理由合计（M3）：label %ld ｜ jmp %ld ｜ jcc %ld ｜ call %ld\n",
         t_bc[BB_LABEL], t_bc[BB_JMP], t_bc[BB_JCC], t_bc[BB_CALL]);
  printf("M4 寄存器（**函数作用域**：首访 load 一次，出口写回一次）：寄存器槽 %ld ｜ 首访装载 %ld ｜ 出口写回 %ld\n", t_rg, t_re, t_sp);
  printf("候选(单块) = M4 条件 ①②③④ 全过（TY_INT ＋ 未取址 ＋ 非数组结构体/托管/参数/引用/暂存/跨调用 ＋ 只在单个基本块内）；\n");
  printf("候选(分块) = 只过 ①②③（不看④）：**按基本块作用域**分配（每块首访 load、块边界 store 回内存）时可用；\n");
  printf("             ⑤（本函数无调用）见行尾标注 —— M5 ② 起 ⑤ 不再当门槛，有调用也分配。\n");
  fflush(stdout);
}
                                                    
static void st_ins(void);
static void st_slot(int off, int wide);
static void st_call(void);

//@fn 1 6f80e2fcb95bbf929fb74a8cd7bf391aed5b9204450d0acd11712916b5f14a64 #01103
static void rsp_assert_ok(const char *where) {
  if (g_rspm != 0)
    error("内部 rsp 对齐违规（%s 前 rsp≡%d，应 ≡0）——压栈未配对或帧未 16 对齐，改 codegen", where, g_rspm);
}

                             
//@fn 1 81f0a41de9db07cb534deb20aace563b62e05d01c8d13ab9e83a87aee5abc99b #01104
void buf_init(Buf *b) { b->data = NULL; b->len = 0; b->cap = 0; }

//@fn 1 dee3a152d153e18a1ea99c56337d3ef5f49e47eeccae6d8843e78a007b0c1f77 #01105
static void buf_grow(Buf *b, size_t need) {
  if (b->len + need <= b->cap) return;
  size_t cap = b->cap ? b->cap * 2 : 64;
  while (cap < b->len + need) cap *= 2;
  b->data = realloc(b->data, cap);
  if (!b->data) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  b->cap = cap;
}

//@fn 1 2b646376d411277ad8348acd18221200037a4ea377e1101e4fc9c4f98816a82a #01106
void buf_byte(Buf *b, uint8_t x) { buf_grow(b, 1); b->data[b->len++] = x; }

//@fn 1 9042febb2cb42b29abc552917eef52bd64f166429d7973bdf65d3b42bd63867b #01107
void buf_bytes(Buf *b, const uint8_t *p, size_t n) {
  buf_grow(b, n);
  memcpy(b->data + b->len, p, n);
  b->len += n;
}

//@fn 1 9bad059d91bd81de85001d6faf11dc1c0979062372b657600a6872f8ef736ee5 #01108
void buf_u32(Buf *b, uint32_t x) {
  buf_byte(b, x & 0xFF);
  buf_byte(b, (x >> 8) & 0xFF);
  buf_byte(b, (x >> 16) & 0xFF);
  buf_byte(b, (x >> 24) & 0xFF);
}

//@fn 1 1f6aed77c3e56c492a685b05f8c5e49861dc542991c1d4c20a143736f01e3ddc #01109
void buf_u64(Buf *b, uint64_t x) {
  for (int i = 0; i < 8; i++) buf_byte(b, (x >> (8 * i)) & 0xFF);
}

//@fn 1 f9aa4d5f62a793499268239a33acf238350904539de00422994ac1d1a515d3c9 #01110
void buf_patch_u32(Buf *b, size_t off, uint32_t x) {
  if (off + 4 > b->len) { fprintf(stderr, "hlc: 内部错误：补丁越界\n"); exit(1); }
  b->data[off] = x & 0xFF;
  b->data[off + 1] = (x >> 8) & 0xFF;
  b->data[off + 2] = (x >> 16) & 0xFF;
  b->data[off + 3] = (x >> 24) & 0xFF;
}

//@fn 1 6f1285b850fc208a84eb362a57f043963ab0f2417858f022ecd71ddc035f9c65 #01111
static void *xmalloc(size_t n) {
  void *p = malloc(n);
  if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  return p;
}

//@fn 1 30dc6c1895c7917dd745716c8a0d4b37dad66e7c8e566f42271a6fb1a4e56594 #01112
static void *xcalloc(size_t n, size_t sz) {
  void *p = calloc(n, sz);
  if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  return p;
}

                                                            
//@fn 1 9ab3a36713c1702ff4c84e3f10c305926ddaab60b63ceeb0d8bc2ce077561bd2 #01113
static unsigned long long dbl_bits(double v) {
  unsigned long long b;
  memcpy(&b, &v, sizeof(b));
  return b;
}

                                                             
//@fn 1 0b68a4570e77fd129f590ecb98559d0648e092018cbbfbd55648e047b2cfd127 #01114
static void ctx_init(FuncCtx *c) {
  buf_init(&c->code);
  c->patches = NULL; c->npatches = 0; c->patches_cap = 0;
  c->label_pos = NULL; c->label_set = NULL; c->nlabels = 0; c->labels_cap = 0;
  c->exit_label_id = 0;
  c->exts = NULL; c->nexts = 0; c->exts_cap = 0;
  c->strrefs = NULL; c->nstrrefs = 0; c->strrefs_cap = 0;
  c->apicalls = NULL; c->napicalls = 0; c->apicalls_cap = 0;
  c->funcaddrs = NULL; c->nfuncaddrs = 0; c->funcaddrs_cap = 0;
  c->dblrefs = NULL; c->ndblrefs = 0; c->dblrefs_cap = 0;
  c->is_main = false;
  c->ret_char = false;
  c->ret_dbl = false;                                
  c->ret_ty = TY_INT;                                
  c->prog = NULL;
  c->disp_off = 0;
                                           
  c->loops = NULL; c->nloops = 0; c->loops_cap = 0;
}

                                
//@fn 1 97fc96725376bedcb4ede36de12e015b8e6895410ed945e0afcaffa1db816194 #01115
static void loop_push(FuncCtx *c, int brk, int cont) {
  if (c->nloops == c->loops_cap) {
    int cap = c->loops_cap ? c->loops_cap * 2 : 16;
    void *p = realloc(c->loops, (size_t)cap * sizeof(*c->loops));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->loops = p; c->loops_cap = cap;
  }
  c->loops[c->nloops].brk = brk;
  c->loops[c->nloops].cont = cont;
  c->loops[c->nloops].is_switch = false;
  c->nloops++;
}

                                                          
                                                     
//@fn 1 81f5a5d9bda896047b0113bfabc8c498003af18b243ba586c316164512c2ac4a #01116
static void loop_push_switch(FuncCtx *c, int end) {
  loop_push(c, end, -1);
  c->loops[c->nloops - 1].is_switch = true;
}

//@fn 1 142cac0a36b541e62c26b6fd6aa8fd8303683cc92855e21271d6efb51923897c #01117
static void loop_pop(FuncCtx *c) {
  if (c->nloops > 0) c->nloops--;
}

                            
//@fn 1 3bf280f285a5cde1824275bc1e7d570d812e420e1ae9624172a8b05976ae9fef #01118
static int new_label(FuncCtx *c) {
  if (c->nlabels == c->labels_cap) {
    size_t cap = c->labels_cap ? c->labels_cap * 2 : 64;
    size_t *pos = realloc(c->label_pos, cap * sizeof(*pos));
    bool *set = realloc(c->label_set, cap * sizeof(*set));
    if (!pos || !set) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->label_pos = pos;
    c->label_set = set;
    c->labels_cap = cap;
  }
  int id = (int)c->nlabels++;
  c->label_set[id] = false;
  return id;
}

                                            
//@fn 1 d3b5da552d519d09c275db570b40e88b2da3aa74573caa568a43d175bde7df5b #01119
static void emit_label(FuncCtx *c, int id) {
                                                             
                                                    
  slotmap_bb_boundary(BB_LABEL);
  c->label_pos[id] = c->code.len;
  c->label_set[id] = true;
}

                       
//@fn 1 00b81a6f109d5a13e617dc2e1e49762522e8603d25ff65cf335349a966e7888b #01120
static void note_patch(FuncCtx *c, int label) {
  if (c->npatches == c->patches_cap) {
    size_t cap = c->patches_cap ? c->patches_cap * 2 : 64;
    Patch *p = realloc(c->patches, cap * sizeof(*p));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->patches = p;
    c->patches_cap = cap;
  }
  c->patches[c->npatches].off = c->code.len;
  c->patches[c->npatches].label = label;
  c->npatches++;
}

                       
//@fn 1 af71b3717f9d7e3f544f46e13e260f330c0e0b4f65d42a5bac44e4d55626d6d0 #01121
static void resolve_patches(FuncCtx *c) {
  for (size_t i = 0; i < c->npatches; i++) {
    int label = c->patches[i].label;
    if (!c->label_set[label]) { fprintf(stderr, "hlc: 内部错误：标签未定义\n"); exit(1); }
    size_t off = c->patches[i].off;
    uint32_t disp = (uint32_t)(c->label_pos[label] - (off + 4));
    buf_patch_u32(&c->code, off, disp);
  }
  c->npatches = 0;
}

                                   
//@fn 1 7d31142fc98c352d273e441b991f19af4708561d689e11751d9845dab41cf63d #01122
static void note_ext(FuncCtx *c, int target) {
  if (c->nexts == c->exts_cap) {
    size_t cap = c->exts_cap ? c->exts_cap * 2 : 16;
    ExtCall *e = realloc(c->exts, cap * sizeof(*e));
    if (!e) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->exts = e;
    c->exts_cap = cap;
  }
  c->exts[c->nexts].off = c->code.len;                      
  c->exts[c->nexts].target = target;
  c->nexts++;
}

                                                     
                                                                
                                                       
  
                                       
                                                                       
                                                                 
                                                                   
                                                          
                                                   
                                                     
                                             
//@fn 1 0d12cd7efc1531609151af922c8850165cb0c43eeb65609d4d1f1bc3f8d28675 #01123
static size_t note_dblref(FuncCtx *c, double v) {
  for (size_t i = 0; i < c->ndblrefs; i++)                            
    if (c->dblrefs[i].bits == dbl_bits(v)) return i;
  if (c->ndblrefs == c->dblrefs_cap) {
    size_t cap = c->dblrefs_cap ? c->dblrefs_cap * 2 : 8;
    DblRef *d = realloc(c->dblrefs, cap * sizeof(*d));
    if (!d) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->dblrefs = d;
    c->dblrefs_cap = cap;
  }
  size_t idx = c->ndblrefs++;
  DblRef *r = &c->dblrefs[idx];
  r->bits = dbl_bits(v);
  r->offs = NULL;
  r->noffs = 0;
  r->offs_cap = 0;
  return idx;
}

                                           
//@fn 1 82b30edb4cc94cbe21fa4258a2000d48b202b9031e0752b353e9daebc12991b1 #01124
static void note_dbluse(FuncCtx *c, size_t idx, size_t off) {
  DblRef *r = &c->dblrefs[idx];
  if (r->noffs == r->offs_cap) {
    size_t cap = r->offs_cap ? r->offs_cap * 2 : 4;
    size_t *p = realloc(r->offs, cap * sizeof(*p));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    r->offs = p;
    r->offs_cap = cap;
  }
  r->offs[r->noffs++] = off;
}

                             
                                                                                
                                                                  
                                                    
                                                                          
//@fn 1 d10ccf87a36b4bd9238acb1da9c844055a6ad7d3c33c906c3e3daf97b66fad43 #01125
static void note_guse(FuncCtx *c, int gi) {
  if (c->nguses == c->guses_cap) {
    size_t cap = c->guses_cap ? c->guses_cap * 2 : 8;
    GUse *p = realloc(c->guses, cap * sizeof(*p));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->guses = p;
    c->guses_cap = cap;
  }
  c->guses[c->nguses].off = c->code.len;                   
  c->guses[c->nguses].gi = gi;
  c->nguses++;
}

                                                 
//@fn 1 110908ffa0624312bae0df0b547505763948e74b86a8884341d5d6943442a394 #01126
static void g_use(FuncCtx *c, int gi) {
  note_guse(c, gi);
  buf_u32(&c->code, 0);
}

                                                       
                                                                         
                                
//@fn 1 c75481a0f820ea7546c7425acc9cf0ce91a06afa834fe1719e3fad65fa7231e8 #01127
static void emit_lea_g(FuncCtx *c, int gi) {                                 
  const uint8_t x[] = {0x48, 0x8D, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
                                                       
                                                                          
                                                                 
                                                                   
//@fn 1 f76332396025c85d400c2170b577b41122f3f93b214c91fdf79e161b78cd7181 #01128
static void emit_load_g64(FuncCtx *c, int gi) {                                               
  const uint8_t x[] = {0x48, 0x8B, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
//@fn 1 92d95adb78b1ff6d224c2df7887898376551097302325162521e6f5bc57eb527 #01129
static void emit_load_gbyte(FuncCtx *c, int gi) {                                           
  const uint8_t x[] = {0x0F, 0xB6, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
                                                                 
//@fn 1 20b13b1ee386d1d2619681857907b25dce0bdf3047e8433fb107d6e82153af67 #01130
static void emit_load_gdbl(FuncCtx *c, int gi) {                                
  const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x05};
  buf_bytes(&c->code, x, 4);
  g_use(c, gi);
}

                                                        
                                                        
//@fn 1 0d9ceff0963ff9b9bbcab69e406f4b332829bdd581e9aa7fca7b0efe8dadd5cc #01131
static void emit_inc_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0xFF, 0x02}; buf_bytes(b, x, 3); }                   
//@fn 1 f53d3c2a5b6dc280a73abf4b83d2e49a28295c23a32d989b1ac769394c9e1866 #01132
static void emit_dec_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0xFF, 0x0A}; buf_bytes(b, x, 3); }                   
//@fn 1 914457d1d4b1e5dee0eb6d57b82c11212acb8f260e039646a96a084bfcce76bb #01133
static void emit_load_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0x8B, 0x02}; buf_bytes(b, x, 3); }                        

                                                           
//@fn 1 dc942b865c3017890bf6c87d5913c4959161df0036b07a0c9aaaca77fc098c9a #01134
static void note_funcaddr(FuncCtx *c, int target) {
  if (c->nfuncaddrs == c->funcaddrs_cap) {
    size_t cap = c->funcaddrs_cap ? c->funcaddrs_cap * 2 : 8;
    FuncAddrRef *f = realloc(c->funcaddrs, cap * sizeof(*f));
    if (!f) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->funcaddrs = f;
    c->funcaddrs_cap = cap;
  }
  c->funcaddrs[c->nfuncaddrs].off = c->code.len;                       
  c->funcaddrs[c->nfuncaddrs].target = target;
  c->nfuncaddrs++;
}

                                                   
//@fn 1 96ff52f6de74dd3b07c8b2860291f1febf6c2bcd0465e4acca49d5c3f0d35e43 #01135
static StrRef *note_strref(FuncCtx *c) {
  if (c->nstrrefs == c->strrefs_cap) {
    size_t cap = c->strrefs_cap ? c->strrefs_cap * 2 : 8;
    StrRef *sr = realloc(c->strrefs, cap * sizeof(*sr));
    if (!sr) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->strrefs = sr;
    c->strrefs_cap = cap;
  }
  return &c->strrefs[c->nstrrefs++];
}

                               
//@fn 1 d8ba5b13f6eaa154cfeef8223de82c1fc2601cc349173713938a82e27972c09e #01136
static void emit_mov_eax_imm(Buf *b, int imm) { buf_byte(b, 0xB8); buf_u32(b, (uint32_t)imm); }
                                                                 
//@fn 1 bc3921b19b0cb75af93404d0cae42a76c1017debdc29ae8004777d4be8f19f9f #01137
static void emit_cmp_eax_imm(Buf *b, int imm) { buf_byte(b, 0x3D); buf_u32(b, (uint32_t)imm); }
//@fn 1 79cf104a522488bc267a1d2095365f6fe150e2f991d8263187f4a4ae2d96246a #01138
static void emit_mov_ecx_eax(Buf *b)          { const uint8_t x[] = {0x89, 0xC1}; buf_bytes(b, x, 2); }
//@fn 1 12a962e22919f350f7c36b18a8af7db39b5029e8da940cbb2b160c70939bc515 #01139
static void emit_push_rax(Buf *b)             { buf_byte(b, 0x50); g_rspm = (g_rspm - 8) & 15; }
//@fn 1 174dc5c0f30256362793da35ad68d1905d5c01f8be61e9e946533bde9e0326df #01140
static void emit_pop_rax(Buf *b)              { buf_byte(b, 0x58); g_rspm = (g_rspm + 8) & 15; }
//@fn 1 dac3f90ef2c87a2fe4f66c73c96bd692bdeb2e1d63359f4c9601022521aeed6b #01141
static void emit_pop_rcx(Buf *b)              { buf_byte(b, 0x59); g_rspm = (g_rspm + 8) & 15; }
//@fn 1 4b0e60265bfb98f26b6d74c810aaf115d877502beb6951c4049ff54f96407f27 #01142
static void emit_pop_rdx(Buf *b)              { buf_byte(b, 0x5A); g_rspm = (g_rspm + 8) & 15; }
//@fn 1 c706fd30d80d0614175093a2e19ca1d1a4488195292e5003399fee21e18afccc #01143
static void emit_pop_r8(Buf *b)               { const uint8_t x[] = {0x41, 0x58}; buf_bytes(b, x, 2); g_rspm = (g_rspm + 8) & 15; }
//@fn 1 6143baa7d467d7813e89fbeeba87ff429bdec0c3e0f912817a9461f0a6bfbc5f #01144
static void emit_pop_r9(Buf *b)               { const uint8_t x[] = {0x41, 0x59}; buf_bytes(b, x, 2); g_rspm = (g_rspm + 8) & 15; }
                                                                     
                                                        
                                                     
                                                     
//@fn 1 174536dd2c51c248ef7047e046a7a06d408aee799559eb846247cdf347836492 #01145
static void emit_push_saved_reg(Buf *b, int r) {
  switch (r) {
    case 0: buf_byte(b, 0x53); break;                                  
    case 1: { const uint8_t x[] = {0x41, 0x54}; buf_bytes(b, x, 2); break; }             
    case 2: { const uint8_t x[] = {0x41, 0x55}; buf_bytes(b, x, 2); break; }             
    case 3: { const uint8_t x[] = {0x41, 0x56}; buf_bytes(b, x, 2); break; }             
    case 4: { const uint8_t x[] = {0x41, 0x57}; buf_bytes(b, x, 2); break; }             
    case 5: buf_byte(b, 0x56); break;                                              
    case 6: buf_byte(b, 0x57); break;                                              
    default: error("内部错误：未知的 callee-saved 寄存器号 %d", r);
  }
  g_rspm = (g_rspm - 8) & 15;
}
//@fn 1 c693fe13e5575a8ca9d3a1b11fa025da005b57f29e949374218fc666872c7e5a #01146
static void emit_pop_saved_reg(Buf *b, int r) {
  switch (r) {
    case 0: buf_byte(b, 0x5B); break;                                 
    case 1: { const uint8_t x[] = {0x41, 0x5C}; buf_bytes(b, x, 2); break; }            
    case 2: { const uint8_t x[] = {0x41, 0x5D}; buf_bytes(b, x, 2); break; }            
    case 3: { const uint8_t x[] = {0x41, 0x5E}; buf_bytes(b, x, 2); break; }            
    case 4: { const uint8_t x[] = {0x41, 0x5F}; buf_bytes(b, x, 2); break; }            
    case 5: buf_byte(b, 0x5E); break;                                             
    case 6: buf_byte(b, 0x5F); break;                                             
    default: error("内部错误：未知的 callee-saved 寄存器号 %d", r);
  }
  g_rspm = (g_rspm + 8) & 15;
}
//@fn 1 117433ca3b078438681614bdf397909e02865c29b32fadd18ae1c9aa002a274f #01147
static void emit_leave(Buf *b)                { buf_byte(b, 0xC9); g_rspm = 8; }                         
//@fn 1 376427323ff6e31d4dc7956e178328eb88e60a19a27c97aae7537c0aebdd62de #01148
static void emit_ret(Buf *b)                  { buf_byte(b, 0xC3); }

                                   
                                                                               
                                    
//@fn 1 dff09ccb54215e0734a90aeb2566b69553cb92a488944c037823dc8a55e9a748 #01149
static void emit_deref_eax(Buf *b)            { const uint8_t x[] = {0x8B, 0x00}; buf_bytes(b, x, 2); }                        
//@fn 1 977d6c6b15761af8bc086ae12ba989b895b296fa65a4eef87f197a49d104a2e7 #01150
static void emit_deref_rax64(Buf *b)          { const uint8_t x[] = {0x48, 0x8B, 0x00}; buf_bytes(b, x, 3); }                               
//@fn 1 070d1aeea963b8aed356442e3989e13e8bac2bbd50ae413e4a232c013dc40d19 #01151
static void emit_store_rax_at_rdx(Buf *b)     { const uint8_t x[] = {0x48, 0x89, 0x02}; buf_bytes(b, x, 3); }                                  
                                             
//@fn 1 14cbd6cbe22ae82a379a10249c9559612cb9eec0d68f7d1fd74f4adb2acc4bd1 #01152
static void emit_store_eax_at_edx(Buf *b)     { const uint8_t x[] = {0x89, 0x02}; buf_bytes(b, x, 2); }
//@fn 1 fb3fd69d1dd07714d7ef0c3e9476f7d586e3f8e21c533f3619ac469c0f291674 #01153
static void emit_load_eax_at_edx(Buf *b)      { const uint8_t x[] = {0x8B, 0x02}; buf_bytes(b, x, 2); }
                                                         
//@fn 1 1a7aca0a33fa080080b58374c942e11a940315788f870d11df174d2826e7144f #01154
static void emit_mov_rdx_rax(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xC2}; buf_bytes(b, x, 3); }
                          
//@fn 1 b44b6af9f2f548e1e1632913a262b352e864852ba756461b59294b24c8f40afb #01155
static void emit_push_rdx(Buf *b)             { buf_byte(b, 0x52); g_rspm = (g_rspm - 8) & 15; }
                                       
//@fn 1 1a874ecbe02b58667288daa788f74a995f7ce84cebaa508e02e163125d6e50e6 #01156
static void emit_inc_mem_edx(Buf *b)          { const uint8_t x[] = {0xFF, 0x02}; buf_bytes(b, x, 2); }
//@fn 1 d5d7208b5be5e28ed4cc6d3e876f294ea648e392294be9d3330da2f65974200c #01157
static void emit_dec_mem_edx(Buf *b)          { const uint8_t x[] = {0xFF, 0x0A}; buf_bytes(b, x, 2); }
//@fn 1 83037f2e63b9acd2e23e6bcc5d97447e78a7993713f068a1050b685c7c585b3d #01158
static void emit_add(Buf *b)                  { const uint8_t x[] = {0x01, 0xC8}; buf_bytes(b, x, 2); }
//@fn 1 db1f04473d06e197b149531f318412f112c78c171509e44b4a12db52b11fddf1 #01159
static void emit_sub(Buf *b)                  { const uint8_t x[] = {0x29, 0xC8}; buf_bytes(b, x, 2); }
                                                                          
                                                       
                                                                
//@fn 1 c6db4e498f6eea7efac82148177250815b119f72422a3e198e209a27e07619a7 #01160
static void emit_add_ecx_eax(Buf *b)          { const uint8_t x[] = {0x01, 0xC1}; buf_bytes(b, x, 2); }               
//@fn 1 63622898c96db7cae607de328ae645c26f34c9f06b84aa4a99d3146da381bcfd #01161
static void emit_sub_ecx_eax(Buf *b)          { const uint8_t x[] = {0x29, 0xC1}; buf_bytes(b, x, 2); }               
//@fn 1 f1606684dd7869f7ec0f86d758d3e58b01ca4cb8dfa150b3b5cfacb8a6f808bb #01162
static void emit_and_ecx_eax(Buf *b)          { const uint8_t x[] = {0x21, 0xC1}; buf_bytes(b, x, 2); }               
//@fn 1 1d142fd5e0af30bc8ef9c8e00033836515357cd68168a15716f71dcb02e5ddfc #01163
static void emit_or_ecx_eax(Buf *b)           { const uint8_t x[] = {0x09, 0xC1}; buf_bytes(b, x, 2); }               
//@fn 1 2c59155355d0b0503e962d53becc17be26d743ae13cf9f69f104b79250b46e8a #01164
static void emit_xor_ecx_eax(Buf *b)          { const uint8_t x[] = {0x31, 0xC1}; buf_bytes(b, x, 2); }               
//@fn 1 e2856095852405093ce9e73ea7c2bf589871e8cefb698b82d0242bf120f44ec7 #01165
static void emit_imul(Buf *b)                 { const uint8_t x[] = {0x0F, 0xAF, 0xC1}; buf_bytes(b, x, 3); }
//@fn 1 80dbefb554ee7be233df5a62671a8efe3f987bfd84a4de4ea06bf63f8c07146e #01166
static void emit_cdq(Buf *b)                  { buf_byte(b, 0x99); }
//@fn 1 26541427339d93a42b2af65b6c08507bfd5c2b87280b834253b85813e7096404 #01167
static void emit_idiv(Buf *b)                 { const uint8_t x[] = {0xF7, 0xF9}; buf_bytes(b, x, 2); }
//@fn 1 5043cc8b534c2061e27401f32d2b2f7409170f0566e6252bba8262de9f515904 #01168
static void emit_mov_eax_edx(Buf *b)          { const uint8_t x[] = {0x89, 0xD0}; buf_bytes(b, x, 2); }
//@fn 1 3f8b7a7d0268316e6adeea09e939b59867ad88e1ff858111f1a15157e20d7a8c #01169
static void emit_neg(Buf *b)                  { const uint8_t x[] = {0xF7, 0xD8}; buf_bytes(b, x, 2); }
                                        
//@fn 1 3c31e15a9274a201320408ff5a34e320f5b55e602c3e8c5fa79f1b4380fb73fc #01170
static void emit_and(Buf *b)                  { const uint8_t x[] = {0x21, 0xC8}; buf_bytes(b, x, 2); }               
//@fn 1 37f27eea7fcf36c16716c25c42f408ee6fc7dfcbb778d69748cd92b126c81579 #01171
static void emit_or(Buf *b)                   { const uint8_t x[] = {0x09, 0xC8}; buf_bytes(b, x, 2); }               
//@fn 1 32bef8590dc2788495ff1ed47c06f36da7f32f2551aeec25c95d376a3581a218 #01172
static void emit_xor(Buf *b)                  { const uint8_t x[] = {0x31, 0xC8}; buf_bytes(b, x, 2); }               
//@fn 1 0f3febfcf630a249fee489b477224babd5d56c897616a5f6bbbc10ca57b41c10 #01173
static void emit_shl(Buf *b)                  { const uint8_t x[] = {0xD3, 0xE0}; buf_bytes(b, x, 2); }                      
//@fn 1 f7001ab504255d40924232fcdb1bba16888b4f3d4c3537c66d3f32e36658d402 #01174
static void emit_sar(Buf *b)                  { const uint8_t x[] = {0xD3, 0xF8}; buf_bytes(b, x, 2); }                       
                                   
//@fn 1 34a41ba53434fe7079da92f7ff452f493bb0243efb5084a034726df4d40245d3 #01175
static void emit_mov_edx_imm(Buf *b, int imm) { buf_byte(b, 0xBA); buf_u32(b, (uint32_t)imm); }                               
//@fn 1 32b3e998b25a1de48d04978c5d6fd2db6f59924f77929de95845f6ac653b0d47 #01176
static void emit_imul_eax_eax(Buf *b)         { const uint8_t x[] = {0x0F, 0xAF, 0xC0}; buf_bytes(b, x, 3); }                            
//@fn 1 f0128e63152e03918a37b53ab0e04cff1876966f650c9e93267b10e4d2887a71 #01177
static void emit_imul_edx_eax(Buf *b)         { const uint8_t x[] = {0x0F, 0xAF, 0xD0}; buf_bytes(b, x, 3); }                           
//@fn 1 8980a320de6508a5aca87e6dbf3a1ee7faf0715f8bad90e6064fcbb949d64994 #01178
static void emit_test_ecx(Buf *b)             { const uint8_t x[] = {0x85, 0xC9}; buf_bytes(b, x, 2); }                      
//@fn 1 03894a87ef4e700323994c245ed8742f7f97be4b9304ebfa028d395bd1cb4ef9 #01179
static void emit_test_cl_1(Buf *b)            { const uint8_t x[] = {0xF6, 0xC1, 0x01}; buf_bytes(b, x, 3); }                      
//@fn 1 71b2b116a3608644bf28c1447a3fad5059d81e2ebe357c211283b7280860c906 #01180
static void emit_sar_ecx_1(Buf *b)            { const uint8_t x[] = {0xD1, 0xF9}; buf_bytes(b, x, 2); }                            
                                                                    
//@fn 1 124f6b6df9efe8b33544c0121dbbb524a194d0722c629f75848d557954741f38 #01181
static void emit_not(Buf *b)                  { const uint8_t x[] = {0xF7, 0xD0}; buf_bytes(b, x, 2); }           

                              
//@fn 1 7bb1d68c857c6d878f73cceb259f06f8d08b0e5e64dd7fc37a146a0a3094c2e9 #01182
static void emit_cmp(Buf *b)                  { const uint8_t x[] = {0x39, 0xC8}; buf_bytes(b, x, 2); }
                
//@fn 1 810315937094298ab8bc28d03dc11cc21b76a78abdbcf58faa7d8d62883e11ce #01183
static void emit_test(Buf *b)                 { const uint8_t x[] = {0x85, 0xC0}; buf_bytes(b, x, 2); }
                           
//@fn 1 82c86493813afc6534686392e172c5ce9ac43c5bd13ba3f2347786af9ab168aa #01184
static void emit_setcc(Buf *b, uint8_t cc)    { buf_byte(b, 0x0F); buf_byte(b, cc); buf_byte(b, 0xC0); }
//@fn 1 1d3fb5f76be835528725553cfe4919cef48ec4fe79c55e1af143ea0a15bfe651 #01185
static void emit_movzx_eax_al(Buf *b)         { const uint8_t x[] = {0x0F, 0xB6, 0xC0}; buf_bytes(b, x, 3); }

                                                                 
                                                             
                                                                               
                                                     
                                                              
                             
                                                                
                                                                         
                                         
                                                                  
                                                                                
//@fn 1 a38a6e975867b540d67ad0c65139c38dbfc0e0dad44b280095b1b5837c62f547 #01186
static void emit_alu_imm(Buf *b, int d, bool wide, int imm) {
  bool imm8ok = (imm >= -128 && imm <= 127);
  if (d == 1 || d == 4 || d == 6) imm8ok = imm8ok && (imm >= 0);                              
  if (imm8ok) {
    if (wide) buf_byte(b, 0x48);
    buf_byte(b, 0x83);
    buf_byte(b, (uint8_t)(0xC0 | (d << 3)));
    buf_byte(b, (uint8_t)imm);
    return;
  }
  static const uint8_t opc[8] = {0x05, 0x0D, 0x15, 0x1D, 0x25, 0x2D, 0x35, 0x3D};
  if (wide) buf_byte(b, 0x48);
  buf_byte(b, opc[d & 7]);
  buf_u32(b, (uint32_t)imm);
}

                                                                          
//@fn 1 978d331e64cca8a87a445b9d0a1bd226e4b3bee35593ee4eb612d2554c2421cc #01187
static void emit_imul_imm(Buf *b, bool wide, int imm) {
  if (wide) buf_byte(b, 0x48);
  buf_byte(b, 0x69);
  buf_byte(b, 0xC0);
  buf_u32(b, (uint32_t)imm);
}

                                                                     
                                            
                                                                            

                                               
                                              
                                                    
//@fn 1 f8107886637f73ac829fae17b7442a7de857e0c85a74fa51ecb5089538bafe4a #01188
static void emit_mov_rcx_rax(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xC1}; buf_bytes(b, x, 3); }               
//@fn 1 0e7d4cc0e40e70f775b51245eb9a1f7275bc4c41b7b864023be6d40c0cd98c88 #01189
static void emit_mov_r8_rax(Buf *b)           { const uint8_t x[] = {0x49, 0x89, 0xC0}; buf_bytes(b, x, 3); }              
//@fn 1 22f17b359e05e7c43f68282de8ab2106c1cec47e6db64e7b47a1622012428762 #01190
static void emit_mov_r9_rax(Buf *b)           { const uint8_t x[] = {0x49, 0x89, 0xC1}; buf_bytes(b, x, 3); }              
//@fn 1 2a25926738cf7e49146a4d757c1c20d6a2516981aca4df4506c1239cc8735fb5 #01191
static void emit_movsxd_rcx_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xC8}; buf_bytes(b, x, 3); }                                              
//@fn 1 97cf90d4090e43b3738844afac3df28474fbdb0441b684a83c1a634b4dfa77e4 #01192
static void emit_movsxd_rax_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xC0}; buf_bytes(b, x, 3); }                                            
                                                               
                                                                       
                                                                 
                                                                             
//@fn 1 d8457bb4cdc12b93202c7c32ac03ada28e20eb99e5e465ca0507299e73212ff3 #01193
static void emit_movsxd_rdx_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xD0}; buf_bytes(b, x, 3); }                  
//@fn 1 473b7470d5f8b44da0dcfe73d7a6f996ca2b0c728f95bf1cb5341c2bb23ae48b #01194
static void emit_movsxd_r8_eax(Buf *b)        { const uint8_t x[] = {0x4C, 0x63, 0xC0}; buf_bytes(b, x, 3); }                 
//@fn 1 b8c699ff2c73aa92b53937da0fa5c68e3471a619c2e2601e38d9c0823ce188b1 #01195
static void emit_movsxd_r9_eax(Buf *b)        { const uint8_t x[] = {0x4C, 0x63, 0xC8}; buf_bytes(b, x, 3); }                 
//@fn 1 4911518aaa06cfdf497fd32b1ccd9c96281d873817f7d31c4ca1b8c26415d353 #01196
static void emit_add64(Buf *b)                { const uint8_t x[] = {0x48, 0x01, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 680749f00ba087a42bb38b050e691d08db67ee5786233c96587fb7422908308a #01197
static void emit_sub64(Buf *b)                { const uint8_t x[] = {0x48, 0x29, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 d6c269a711b7b79f600a7637599ff224d6f8ed5ec350068914e66905e737e705 #01198
static void emit_cmp64(Buf *b)                { const uint8_t x[] = {0x48, 0x39, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 ce381541661aaf6c5ccf702e303213c507bb90c6bfeb4589cde49298892237a2 #01199
static void emit_test64(Buf *b)               { const uint8_t x[] = {0x48, 0x85, 0xC0}; buf_bytes(b, x, 3); }                

                                            
                                                
                                                  
                                                                    
                                                                            
                                                                       
                                                        
//@fn 1 0eed624d8fd481ac568cdaa37802f938ec87396d3b9093d478db200d81e70331 #01200
static void emit_imul64(Buf *b)               { const uint8_t x[] = {0x48, 0x0F, 0xAF, 0xC1}; buf_bytes(b, x, 4); }                
//@fn 1 b531743189c51ff5209975c934570d40a4e9781f73f9a7ddeac480410f46dc8c #01201
static void emit_and64(Buf *b)                { const uint8_t x[] = {0x48, 0x21, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 96cb35ade3db3b502c08cf7a9fde625716724fb3ee0cca0e2bc7ace9f9a23eba #01202
static void emit_or64(Buf *b)                 { const uint8_t x[] = {0x48, 0x09, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 5266315ae5a5434fef343f645c45c4eb6506b2a2daffe7cbc47e145ae7d7e403 #01203
static void emit_xor64(Buf *b)                { const uint8_t x[] = {0x48, 0x31, 0xC8}; buf_bytes(b, x, 3); }               
//@fn 1 f98bedcd08b06720304d34022f3bcc560649df7c2c83a83ef277a9e75078c70f #01204
static void emit_shl64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xE0}; buf_bytes(b, x, 3); }              
//@fn 1 6d77c5350c8a81b6da920a4922e942e46315c857f31161623e55c0b2265f384a #01205
static void emit_sar64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xF8}; buf_bytes(b, x, 3); }                       
//@fn 1 938f1d71d21cb3031e01bc9fab1a2855a0eec1ead33319559bcdb1b599eb4acf #01206
static void emit_not64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xD0}; buf_bytes(b, x, 3); }           
//@fn 1 25975eed6c976628b85ebd2722bb0d23b1403e1d98f0832c9f77273204248238 #01207
static void emit_neg64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xD8}; buf_bytes(b, x, 3); }           
//@fn 1 12c9edc1b752f03613c084b9daaf8c5037a8ade6ff704a87c5b516aaddc186b2 #01208
static void emit_cqo(Buf *b)                  { const uint8_t x[] = {0x48, 0x99}; buf_bytes(b, x, 2); }                             
//@fn 1 d454db2f007f43fb1d1ce5dce7cebe25c2fe138d801544b31545171c3cdb95bc #01209
static void emit_idiv64(Buf *b)               { const uint8_t x[] = {0x48, 0xF7, 0xF9}; buf_bytes(b, x, 3); }                           
//@fn 1 a32fd999d20bdf7405c68e8a215542b30ecf748ada61e743208bcd28217b280c #01210
static void emit_mov_rax_rdx64(Buf *b)        { const uint8_t x[] = {0x48, 0x89, 0xD0}; buf_bytes(b, x, 3); }                    
                                                                         
//@fn 1 6ac9029a585943fae14f7c3f72774778f8384d14cb0a42aa794148828b9b5fe7 #01211
static void emit_l2i(Buf *b)                  { const uint8_t x[] = {0x89, 0xC0}; buf_bytes(b, x, 2); }
                                                     
                                                            
                                                                       
                                                         
//@fn 1 edc9b8edb69d49ec2cb46157ae46676b64d8d3020f68f39e420b5e94361911e9 #01212
static void emit_shr(Buf *b)                  { const uint8_t x[] = {0xD3, 0xE8}; buf_bytes(b, x, 2); }                    
//@fn 1 c6d0f225ee50c26f315edf7b7f20defcfc2b9ee2f915cf3fe00a09deaa85cbdb #01213
static void emit_shr64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xE8}; buf_bytes(b, x, 3); }              
//@fn 1 71f44fb98bf4793d670a3505805843b463973b50bbbc839ade0d5a6d501b05a5 #01214
static void emit_xor_edx_edx(Buf *b)          { const uint8_t x[] = {0x31, 0xD2}; buf_bytes(b, x, 2); }                     
//@fn 1 34327f6206d0967294be9d9a00cf42476977425cb6476a9f2be5ef68d9363952 #01215
static void emit_xor_rdx_rdx(Buf *b)          { const uint8_t x[] = {0x48, 0x31, 0xD2}; buf_bytes(b, x, 3); }               
//@fn 1 a7ed2d4cdbf120cbad253dc102a0988fec9e5c8e660f5f6c569c50be2cb24792 #01216
static void emit_div(Buf *b)                  { const uint8_t x[] = {0xF7, 0xF1}; buf_bytes(b, x, 2); }                         
//@fn 1 610113bf0aacc0095e15d69b13c1397510c65d18cd53ba7d6426901b589a062e #01217
static void emit_div64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xF1}; buf_bytes(b, x, 3); }                   
                                                                      
//@fn 1 bfb079f045fe21e0a5d819487b8c66ebd098c64774b1df5d6c8360654dc3cadb #01218
static void emit_u2l(Buf *b)                  { const uint8_t x[] = {0x89, 0xC0}; buf_bytes(b, x, 2); }
                                                                           
                                                                   
                                            
                                                             
                                                                               
                                           
                                                
                                            
                                                      
                  
                                      
                   
                                             
                                            
                                                            
                                                       
                                       
//@fn 1 f9f871f55a00cc701607506f39cf5fae7a939f61159bd268c8e3f4e3028be823 #01219
static void emit_mov_rax_imm64(Buf *b, long long v) {
  if (v >= -2147483648LL && v <= 2147483647LL) {
    const uint8_t x[] = {0x48, 0xC7, 0xC0};
    buf_bytes(b, x, 3);
    buf_u32(b, (uint32_t)(int)v);
    return;
  }
                                                               
                                          
  uint64_t uv = (uint64_t)v;
  if (uv >= FLINT_IMAGE_BASE && uv < FLINT_IMAGE_BASE + 0x100000000ULL) {
    const uint8_t m1[] = {0xB8};                                  
    buf_bytes(b, m1, 1);
    buf_u32(b, (uint32_t)(uv >> 32));                   
    const uint8_t s1[] = {0x48, 0xC1, 0xE0, 0x20};               
    buf_bytes(b, s1, 4);
    const uint8_t m2[] = {0xB9};                                  
    buf_bytes(b, m2, 1);
    buf_u32(b, (uint32_t)(uv & 0xFFFFFFFFULL));         
    const uint8_t o1[] = {0x48, 0x09, 0xC8};                   
    buf_bytes(b, o1, 3);
    return;
  }
  buf_byte(b, 0x48);
  buf_byte(b, 0xB8);
  buf_u64(b, (uint64_t)v);
}

                            
//@fn 1 41699593c2eef02fd2c0479c53a2fb69aacd0820458a3776e566445be8c2c329 #01220
static void emit_push_rcx(Buf *b)             { buf_byte(b, 0x51); g_rspm = (g_rspm - 8) & 15; }                        
//@fn 1 b7e6fd011b276cb8ade44b772a4970a94cff40bf0caacaaa7d54e28e1b564beb #01221
static void emit_lea_rax_rdx8(Buf *b)         { const uint8_t x[] = {0x48, 0x8D, 0x42, 0x08}; buf_bytes(b, x, 4); }                               
//@fn 1 b9a0871d908d8709aae849c758ac55c6e99a99a4b8e0d72fa8e6727ec3f1b91d #01222
static void emit_sub_rax8(Buf *b)             { const uint8_t x[] = {0x48, 0x83, 0xE8, 0x08}; buf_bytes(b, x, 4); }                       
//@fn 1 9888f0eda94d8ea19df2fe915456aa3854d37d26f7bb8ff46114c4c740fdc204 #01223
static void emit_mov_rax_rdx(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xD0}; buf_bytes(b, x, 3); }               
//@fn 1 2bb7162d275c2f6e66893e15e4ffc4af43ed1b6cdf23ade1929777af6b03df4c #01224
static void emit_inc_eax(Buf *b)              { const uint8_t x[] = {0x83, 0xC0, 0x01}; buf_bytes(b, x, 3); }                         
//@fn 1 5e2e66d9852b9dd0cd472ff60837ec529403c65e2340104c8610b5376ee4400f #01225
static void emit_dec_eax(Buf *b)              { const uint8_t x[] = {0x83, 0xC0, 0xFF}; buf_bytes(b, x, 3); }                          
//@fn 1 1a8f814fe75dd2727b6a58b1799eaee85be125cff295c547d23925a45055e10c #01226
static void emit_inc_rax(Buf *b)              { const uint8_t x[] = {0x48, 0xFF, 0xC0}; buf_bytes(b, x, 3); }                                                          
//@fn 1 dbb07b20c71375cac06fe2e118e370c5974ec6587187d0984b09a352234e2d82 #01227
static void emit_dec_rax(Buf *b)              { const uint8_t x[] = {0x48, 0xFF, 0xC8}; buf_bytes(b, x, 3); }                                        

//@fn 1 84948b4fba99cea765296f47a5f9f70f245d6170f9f94fd0b9545600b99f8680 #01228
static void emit_push_rbp(Buf *b)             { buf_byte(b, 0x55); g_rspm = (g_rspm - 8) & 15; }
                                                                    
                                                                   
#define FRAME_SLOT_BYTES 8
//@fn 1 43debdefec7d2e138b5552b30c387db140f6c812272612c8aa08eb567158593d #01229
static void emit_mov_rbp_rsp(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xE5}; buf_bytes(b, x, 3); }

//@fn 1 5d7563c397f69d48f8bbb64f2669b0c10a981f9ed184358b4b95ee67240fea9d #01230
static void emit_sub_rsp(Buf *b, int imm) {
  g_rspm = (g_rspm - imm) & 15;
  if (imm <= 127) {
    const uint8_t x[] = {0x48, 0x83, 0xEC, (uint8_t)imm};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x81); buf_byte(b, 0xEC); buf_u32(b, (uint32_t)imm);
  }
}

                                              
//@fn 1 8fe0848d5d539e2c84aef40f24ae6fa85285ffd6725a89ed530f60a848ac6c55 #01231
static void emit_add_rsp(Buf *b, int imm) {
  g_rspm = (g_rspm + imm) & 15;
  if (imm <= 127) {
    const uint8_t x[] = {0x48, 0x83, 0xC4, (uint8_t)imm};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x81); buf_byte(b, 0xC4); buf_u32(b, (uint32_t)imm);
  }
}

                                                      
                                                          
                                                   
                                                                   
                                                                 
                                        
//@fn 1 b828bc1920c8cca59fbca0100e8be140f6135dc0828220e8df5979b04d12ee8d #01232
static void emit_stack_alloc(Buf *b, int frame) {
  const uint8_t probe[] = {0xC6, 0x04, 0x24, 0x00};                           
  int rem = frame;
  while (rem > 4096) {
    emit_sub_rsp(b, 4096);
    buf_bytes(b, probe, 4);
    rem -= 4096;
  }
  if (rem > 0) emit_sub_rsp(b, rem);
}

                                                                           
                                                               
                                                            
                                                     
                                             
                                                                       
                                                      
                                                                            
                                                         
//@fn 1 b42e88ceae9bf1a3a1bde2f7f2ea675f1ef4802696f26f4a2af7f15553f1cf1d #01233
static void emit_load_byte_at_rax(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0x00}; buf_bytes(b, x, 3); }                         
//@fn 1 00046e730f450dababcd476cb70ef1fef7690a8bdffdb3ffafc5bbd6f123d7ff #01234
static void emit_load_byte_at_rdx(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0x02}; buf_bytes(b, x, 3); }                         
//@fn 1 53b3086afa59b0464c95d3170397c9425da02497039f2d5dc234d41d18546b59 #01235
static void emit_store_byte_at_rdx(Buf *b) { const uint8_t x[] = {0x88, 0x02}; buf_bytes(b, x, 2); }                      
                                                              
//@fn 1 df3a8ee5ca2b19fd0c38ba007b8d9180ef817bdc777fbfdd883ae4ba690a4552 #01236
static void emit_inc_byte_at_edx(Buf *b) { const uint8_t x[] = {0xFE, 0x02}; buf_bytes(b, x, 2); }                  
//@fn 1 475b09befdb6820e9ec6d74303e0803c9d7b058973ee4e51e3bd1d81605fd212 #01237
static void emit_dec_byte_at_edx(Buf *b) { const uint8_t x[] = {0xFE, 0x0A}; buf_bytes(b, x, 2); }                  
                                                                             
                                                          
//@fn 1 0126d5414b46c9b715ca328eb0569e0589a3c4b10791fd84caf109003b1e9442 #01238
static bool lv_is_char(Node *lv) { return ty_is8(lv->ty); }
                                                
                                                                             
                                                                
                                                                              
                                                                      

                                       
//@fn 1 63dd3fcc6cd2e7a5c7d5bdc0aeba3825705b996aed65fadd6e877d6001168712 #01239
static void emit_call_iat(Buf *b, size_t *disp_off) {
  rsp_assert_ok("ExitProcess 调用");              
  slotmap_note_call();                                           
  st_call(); st_ins();
  buf_byte(b, 0xFF);
  buf_byte(b, 0x15);
  *disp_off = b->len;
  buf_u32(b, 0);
}

                                   
//@fn 1 eff1f5c679c48b84731d83c67c2305d9677491c1173515c74055f5834417b00c #01240
static void emit_jmp_label(FuncCtx *c, int label) {
  slotmap_bb_boundary(BB_JMP);                                          
  buf_byte(&c->code, 0xE9);
  note_patch(c, label);
  buf_u32(&c->code, 0);
}

                                                                                        
//@fn 1 71619a545964bf66c807a105a7c6ddc74f25d0a0807f195965900daf6d11ccac #01241
static void emit_jcc_label(FuncCtx *c, uint8_t cc, int label) {
  slotmap_bb_boundary(BB_JCC);                                     
  buf_byte(&c->code, 0x0F);
  buf_byte(&c->code, cc);
  note_patch(c, label);
  buf_u32(&c->code, 0);
}

                                  
static void gen_expr(FuncCtx *c, Node *node);
static void gen_stmt(FuncCtx *c, Node *node);

                                       
                       
                                  
                                                   
                                                                       
                                                         
//@fn 1 20b3375e9fec4741d1a55a6dd8f3087471c49ed72073a423325e13292e333dff #01242
static bool is_addr_expr(Node *n) {
  if (!n) return false;
  switch (n->kind) {
    case ND_STR: return true;
    case ND_ADDR: return true;
    case ND_FUNC_ADDR: return true;                                
    case ND_VAR:
      if (n->is_ref) return n->ty == TY_STRUCT;                                
                                                  
      return n->ty == TY_PTR || n->ty == TY_ARR || n->ty == TY_STRUCT || n->ty == TY_FUNCPTR;
    case ND_ADD: case ND_SUB:
      return is_addr_expr(n->lhs) || is_addr_expr(n->rhs);
    case ND_DEREF: return n->ty == TY_PTR || n->ty == TY_FUNCPTR;                               
    case ND_CALL: return n->ty == TY_PTR;                                         
    case ND_APICALL: return n->ty == TY_PTR;                                    
    case ND_NEW: return true;                                            
                                                                   
                                                
    case ND_TERN: return n->ty == TY_PTR;
                                                                         
    case ND_CAST: return n->ty == TY_PTR;
    default: return false;
  }
}

                                       
                                                                  
                                                     
                                  
                                                            
                                                        
                                                  
                                                  
//@fn 1 63f93a1773e645e930dc5c57134ec982ca65a0a1a398bb20d172d31bcf91aec1 #01243
static bool is64_value(Node *n) { return is_addr_expr(n) || expr_is_i64(n); }

                                                                  
                                                                     
                                                                        
                                                                
                                                                   
                                                                    
                                                              
                                                          
                                                               
                                           
                                                         
                                                        
//@fn 1 0ae420e1f9c1fc8900af9763edeb568aa8fd31b05f25495368719889bbda83db #01244
static bool slot_marked(int off) {
  (void)off;
  return false;
}

                                                  
                                                                  
//@fn 1 6d10ae1deebeecc38ef1b8ee870734b21ddb4cffeca9dbf5ddb3ed11e107dcc7 #01245
static bool is_addr_value(Node *n) {
  if (!n) return false;
  switch (n->kind) {
    case ND_STR: case ND_ADDR: case ND_FUNC_ADDR: case ND_NEW: return true;
    case ND_VAR:
      if (n->is_ref) return n->ty == TY_STRUCT;
                                                                  
                                              
                                                                   
                                                         
      if (n->ty == TY_INT && !n->is_global) return slot_marked(n->offset);                                         
                                               
      return n->ty == TY_PTR || n->ty == TY_ARR || n->ty == TY_STRUCT || n->ty == TY_FUNCPTR;
    case ND_DEREF: return n->ty == TY_PTR || n->ty == TY_FUNCPTR;                          
    case ND_CALL: case ND_APICALL: return n->ty == TY_PTR;
                                                                     
                                                            
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC:
      return is_addr_value(n->lhs);
    case ND_ASSIGN: return is_addr_value(n->rhs);                    
    case ND_ADD: return is_addr_value(n->lhs) || is_addr_value(n->rhs);
    case ND_SUB:
      if (is_addr_value(n->lhs) && is_addr_value(n->rhs)) return false;                          
      return is_addr_value(n->lhs) || is_addr_value(n->rhs);
    case ND_TERN: return n->ty == TY_PTR;                                  
                                                          
    case ND_CAST: return n->ty == TY_PTR;
    default: return false;
  }
}

                                     
                                                                               
                                                                                     
                                                                        
                                                          
                                                               
                                                                         
                                                        
                                                              
//@fn 1 2f0a583dca1ff8d961040300a0eee16158138f44e49f813880892f29739d0e01 #01246
static bool addr_diff_is_scalar(Node *n) {
  if (!n || n->kind != ND_SUB) return false;
  return is_addr_value(n->lhs) && is_addr_value(n->rhs);
}

                                                                
                                                                    
                                                                           
                                                                                          
                                                             
                                                                      
                                                                   
                                                                               
//@fn 1 09e537d2965d399d7264f6b7565220485e60cf3aafecec7c0a192b178792d7f0 #01247
static void emit_arg_rax_to_gp(Buf *b, int gi, Node *arg) {
                                                            
  bool addr = is_addr_value(arg) || is_addr_expr(arg) || expr_is_i64(arg);
  if (gi == 0)      { if (addr) emit_mov_rcx_rax(b); else emit_movsxd_rcx_eax(b); }
  else if (gi == 1) { if (addr) emit_mov_rdx_rax(b); else emit_movsxd_rdx_eax(b); }
  else if (gi == 2) { if (addr) emit_mov_r8_rax(b);  else emit_movsxd_r8_eax(b); }
  else              { if (addr) emit_mov_r9_rax(b);  else emit_movsxd_r9_eax(b); }
}

                                                                         
                                                        
                                              
                                                      
                                                        
                                                                       
                                                                 
static void error_at_node(Node *n, const char *msg);                         
//@fn 1 a5c8d7e3e92f1c0f4b92a1a240c5d3ab3e02601cab213ad71e45a42fbe16e69d #01248
static bool ai_pass(Node *n) {
  bool changed = false;
  for (; n; n = n->next) {
                                                                 
    if (n->kind == ND_ASSIGN && n->lhs && n->lhs->kind == ND_VAR && !n->lhs->is_global &&
        !n->lhs->is_ref && n->lhs->ty == TY_INT && is_addr_value(n->rhs))
      error_at_node(n,
        "地址值（64 位）不能装进 4 字节的 int 变量——本地标量 int 按 C 语义只占 4 字节，装不下地址；"
        "编译器不再把该槽自动扩成 8 字节（静默截断/写穿邻变量都不允许）。"
        "请把变量声明成 int *（保存指针）或用 int_64（保存地址/句柄的整数形式）");
    if (n->lhs) changed |= ai_pass(n->lhs);
    if (n->rhs) changed |= ai_pass(n->rhs);
    if (n->els) changed |= ai_pass(n->els);
    if (n->init) changed |= ai_pass(n->init);
    if (n->cond) changed |= ai_pass(n->cond);
    if (n->inc) changed |= ai_pass(n->inc);
  }
  return changed;
}

                                                             
                                                   
                                           
//@fn 1 9b1744cc9b9649772f8b1dff92f5f713a1052bf5d1db204c7a07778b0a699fbd #01249
static void slotmap_declare_ast(Node *n) {
  for (; n; n = n->next) {
    if (n->kind == ND_VAR && !n->is_global) {                              
      unsigned f = 0;
      if (n->ty == TY_ARR || n->ty == TY_STRUCT) f |= SF_AGGREGATE;                  
      if (n->is_ref) f |= SF_REF;                                                   
      if (n->is_own || n->is_share) f |= SF_MANAGED;                                   
                                                                   
      if (n->ty == TY_INT && slot_marked(n->offset)) f |= SF_T1ADDR;                       
      slotmap_declare(n->offset, n->ty, f);
    }
                                                
                                                 
                                                        
                                                                              
                                                               
                                                                              
                                                                    
                                                                             
    if (n->kind == ND_ADDR && n->lhs && n->lhs->kind == ND_VAR && !n->lhs->is_global)
      slotmap_declare(n->lhs->offset, n->lhs->ty, SF_ADDRESSED | SF_NOREG);       
    if (n->kind == ND_REF_BIND && n->rhs && n->rhs->kind == ND_VAR && !n->rhs->is_global)
      slotmap_declare(n->rhs->offset, n->rhs->ty, SF_ADDRESSED | SF_NOREG);               
    if (n->lhs) slotmap_declare_ast(n->lhs);
    if (n->rhs) slotmap_declare_ast(n->rhs);
    if (n->els) slotmap_declare_ast(n->els);
    if (n->init) slotmap_declare_ast(n->init);
    if (n->cond) slotmap_declare_ast(n->cond);
    if (n->inc) slotmap_declare_ast(n->inc);
  }
}

                                                  
                                                               
                                                                         
                                                             
                                           
//@fn 1 b8bf757573812dc78e4b75f3c471ee2dc338f0a8b0f21b4a093a888a4d23c522 #01250
static bool ast_has_call(Node *n) {
  for (; n; n = n->next) {
    if (n->kind == ND_CALL || n->kind == ND_APICALL || n->kind == ND_NEW) return true;
    if (n->lhs && ast_has_call(n->lhs)) return true;
    if (n->rhs && ast_has_call(n->rhs)) return true;
    if (n->els && ast_has_call(n->els)) return true;
    if (n->init && ast_has_call(n->init)) return true;
    if (n->cond && ast_has_call(n->cond)) return true;
    if (n->inc && ast_has_call(n->inc)) return true;
  }
  return false;
}

                                         
                                                                            
                                                                                          
                                                                                
                                     
                                                                        
                                                                       
                                                                              
                                                     
                                                               
                                                  
                                                                        
                                           
//@fn 1 982d2681d7cf2e3ffbb1f40d4e673a410ff40907c8406d79e6461baad5c72fce #01251
static bool is_local_array_var(Node *n) {
  return n && n->kind == ND_VAR && n->ty == TY_ARR && !n->is_ref && !n->is_global;
}
//@fn 1 6b844730a4fa3dde25db4d0f94468f8bebc837c9aec80984548f2a3eaf66f32d #01252
static bool is_local_ptr_var(Node *n) {
  return n && n->kind == ND_VAR && n->ty == TY_PTR && !n->is_ref && !n->is_global;
}

                                       
                                                               
//@fn 1 ab8577fd4bb1ef93f1d8b5dd4395a86ac47c75dc12fecc747298c64a26da3042 #01253
static bool is_nonneg_idx(Node *n) {
  if (!n) return false;
  if (n->kind == ND_NUM) return n->val >= 0;
  if (n->kind == ND_VAR) return ty_is8(n->ty) && !n->is_ref && !n->is_global;                        
  if (n->kind == ND_BITAND) {
    if (n->rhs && n->rhs->kind == ND_NUM && n->rhs->val >= 0) return true;
    if (n->lhs && n->lhs->kind == ND_NUM && n->lhs->val >= 0) return true;
  }
  return false;
}

                                                                
//@fn 1 e09bb0ee01aca9d4d2f29824fb6bf698d51b0304aa97227565a9cc2c1a42172c #01254
static bool is_pure_expr(Node *n) {
  if (!n) return true;
  switch (n->kind) {
    case ND_NUM: case ND_DBL: case ND_STR: case ND_VAR: case ND_DEREF: return true;
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV: case ND_MOD:
    case ND_BITAND: case ND_BITOR: case ND_BITXOR: case ND_SHL: case ND_SHR:
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE: case ND_GT: case ND_GE:
    case ND_LOGAND: case ND_LOGOR:
      return is_pure_expr(n->lhs) && is_pure_expr(n->rhs);
    case ND_NEG: case ND_NOT: case ND_BITNOT: case ND_I2D: case ND_D2I: case ND_ADDR:
    case ND_CAST: case ND_U2L:                                    
      return is_pure_expr(n->lhs);
    default: return false;                                            
  }
}

                                                                              
//@fn 1 b095265ccd1bbc42259b588b8d84071e9b65e9e976110f122d74b1839a458fbb #01255
static bool split_elem_addr(Node *addr, Node **base, Node **idx, int *scale) {
  if (!addr || addr->kind != ND_ADD || !addr->lhs || !addr->rhs) return false;
  Node *l = addr->lhs, *r = addr->rhs;
  if (r->kind == ND_MUL && r->rhs && r->rhs->kind == ND_NUM) { *base = l; *idx = r->lhs; *scale = r->rhs->val; return true; }
  if (l->kind == ND_MUL && l->rhs && l->rhs->kind == ND_NUM) { *base = r; *idx = l->lhs; *scale = l->rhs->val; return true; }
  if (r->kind == ND_NUM) { *base = l; *idx = r; *scale = 1; return true; }                  
  return false;
}

                                                  
//@fn 1 63299e699731fbdc443eaeaf09036f00529efaf011a5be8a25e6f3a6632fb4c6 #01256
static bool make_elem_addr(Node *addr, ElemAddr *ea, Node **idx_out) {
  Node *base = NULL, *idx = NULL; int scale = 1;
  if (!split_elem_addr(addr, &base, &idx, &scale)) return false;
  if (!is_local_array_var(base)) return false;
  if (scale != 1 && scale != 2 && scale != 4 && scale != 8) return false;               
  if (idx->kind == ND_NUM) {
    long long d = -(long long)base->offset + (long long)idx->val * scale;
    if (d < -0x7FFFFFFFL || d > 0x7FFFFFFFL) return false;                                     
    ea->base_off = base->offset; ea->scale = scale; ea->has_idx = 0; ea->cidx = idx->val;
    if (idx_out) *idx_out = NULL;
    return true;
  }
  if (!is_nonneg_idx(idx)) return false;
  ea->base_off = base->offset; ea->scale = scale; ea->has_idx = 1; ea->cidx = 0;
  if (idx_out) *idx_out = idx;
  return true;
}

                                                  
//@fn 1 0c077deb3ecf533640e8667253fa9487c8e1e9debbc296338d8f15aeeed07a26 #01257
static bool try_gen_elem_addr(FuncCtx *c, Node *node) {
  ElemAddr ea; Node *idx = NULL;
  if (make_elem_addr(node, &ea, &idx)) {                   
    if (ea.has_idx) gen_expr(c, idx);                                              
    slot_elem_lea(&c->code, &ea);
    return true;
  }
                                                                    
  Node *base = NULL; int scale = 1;
  if (!split_elem_addr(node, &base, &idx, &scale)) return false;
  if (!is_local_ptr_var(base)) return false;
  if (scale != 1 && scale != 2 && scale != 4 && scale != 8) return false;
                                                                             
                                                                                   
                                                                   
                                                                  
  if (idx->kind == ND_NUM) {
    long disp = (long)idx->val * (long)scale;
    if (idx->val == 0) return false;                                        
    if (disp < -2147483647L - 1L || disp > 2147483647L) return false;                     
    slot_load_ptr_rcx64(&c->code, base->offset);                     
    slot_lea_ptr_disp_rax(&c->code, disp);                                        
    return true;
  }
                                                            
                                                     
                                                           
                                             
                                                         
                                                                      
                               
  if (!is_nonneg_idx(idx)) return false;
  gen_expr(c, idx);                                                
  slot_load_ptr_rcx64(&c->code, base->offset);                      
  slot_lea_ptr_idx_rax(&c->code, scale);
  return true;
}

                               
//@fn 1 3055110a2f0cc20c157f0516941f8c159c59dd98cd7145214f1a49b4e5dbdb23 #01258
static bool elem_of(Node *n, ElemAddr *ea, Node **idx) {
  if (!n || n->kind != ND_DEREF || n->ty != TY_INT) return false;
  return n->lhs && make_elem_addr(n->lhs, ea, idx);
}

                                                                
//@fn 1 58bf8ea40e1212ae600d9af681e453f1b6a4feae9d4e076e477f5db00b649053 #01259
static bool same_int_expr(Node *a, Node *b) {
  if (!a || !b) return a == b;
  if (a->kind != b->kind) return false;
  switch (a->kind) {
    case ND_NUM: return a->val == b->val;
    case ND_VAR: return a->offset == b->offset && a->ty == b->ty
                     && a->is_ref == b->is_ref && a->is_global == b->is_global;
    case ND_BITAND: case ND_ADD: case ND_SUB: case ND_MUL:
      return same_int_expr(a->lhs, b->lhs) && same_int_expr(a->rhs, b->rhs);
    default: return false;
  }
}
//@fn 1 8fa75bf216d6559047888d661aaf7f7b4e17e046d6b84e21038abc8ba3203634 #01260
static bool same_elem(Node *x, Node *y) {
  ElemAddr ex, ey; Node *ix = NULL, *iy = NULL;
  if (!elem_of(x, &ex, &ix) || !elem_of(y, &ey, &iy)) return false;
  if (ex.base_off != ey.base_off || ex.scale != ey.scale || ex.has_idx != ey.has_idx) return false;
  if (!ex.has_idx) return ex.cidx == ey.cidx;
  return same_int_expr(ix, iy);
}

                                                
                                          
                                                                           
                                                               
                      
                                               
                                                                        
                         
                                                           
//@fn 1 2d9deb3b75106f6bc3df780edbb19bfc486623935fd735337b04312b91a378c8 #01261
static bool same_int_var(Node *a, Node *b) {
  return a && b && a->kind == ND_VAR && b->kind == ND_VAR
      && !a->is_ref && !b->is_ref && !a->is_global && !b->is_global
      && a->ty == TY_INT && b->ty == TY_INT && a->offset == b->offset;
}
//@fn 1 875629ab3539d6d990a7ca9b4950826a00abbbd8541900e65a3f008545361543 #01262
static bool is_reg_int_var(Node *n) {
  return n && n->kind == ND_VAR && !n->is_ref && !n->is_global && n->ty == TY_INT
      && slotmap_kind_of(n->offset) == SLOTK_REG;
}

                                                                              
                                              
                                                
                                                          
                                                              
//@fn 1 38d23fcf9cf89bad9f44c377538f200a0a68717c7081cc175b4ecd870ffc0b38 #01263
static bool try_fused_self_elem(FuncCtx *c, Node *st, Node *t, int incdec) {
  ElemAddr ea; Node *idx = NULL;
  if (!elem_of(t, &ea, &idx)) return false;
                                                                                
                                                                
                                                                      
                                                     
  if (ea.has_idx && !is_pure_expr(idx)) return false;
  if (incdec != 0) {                                                       
    if (ea.has_idx) gen_expr(c, idx);
    if (incdec > 0) slot_elem_inc(&c->code, &ea);
    else            slot_elem_dec(&c->code, &ea);
    return true;
  }
  Node *r = st->rhs;
  if (!r) return false;
                              
  if (st->kind == ND_ADD_ASSIGN || st->kind == ND_SUB_ASSIGN) {
    int sign = (st->kind == ND_ADD_ASSIGN) ? 1 : -1;
    if (r->kind == ND_NUM) {
      if (ea.has_idx) gen_expr(c, idx);
      slot_elem_add_imm(&c->code, &ea, sign * r->val);
      return true;
    }
    if (sign == 1 && is_reg_int_var(r)) {
      if (ea.has_idx) gen_expr(c, idx);
      slot_elem_add_slot(&c->code, &ea, r->offset);
      return true;
    }
    return false;
  }
  if (st->kind != ND_ASSIGN) return false;
                                          
  if ((r->kind == ND_ADD || r->kind == ND_SUB) && same_elem(t, r->lhs)) {
    int sign = (r->kind == ND_ADD) ? 1 : -1;
    if (r->rhs && r->rhs->kind == ND_NUM) {
      if (ea.has_idx) gen_expr(c, idx);
      slot_elem_add_imm(&c->code, &ea, sign * r->rhs->val);
      return true;
    }
    if (sign == 1 && is_reg_int_var(r->rhs)) {
      if (ea.has_idx) gen_expr(c, idx);
      slot_elem_add_slot(&c->code, &ea, r->rhs->offset);
      return true;
    }
  }
                                                                    
  if (r->kind == ND_BITAND && r->rhs && r->rhs->kind == ND_NUM && r->lhs
      && r->lhs->kind == ND_ADD && same_elem(t, r->lhs->lhs) && is_reg_int_var(r->lhs->rhs)) {
    if (ea.has_idx) gen_expr(c, idx);
    slot_elem_add_slot(&c->code, &ea, r->lhs->rhs->offset);
    slot_elem_and_imm(&c->code, &ea, r->rhs->val);
    return true;
  }
  return false;
}

                                          
static Node *inl_find_param(Node *n, int off);
static bool inl_is_param_leaf(Node *n, Node *param);

//@fn 1 a1b10db2fcae9cb9e124cf91bf69afc2e5c13bce683b3d155792676b2784b9c1 #01264
static bool try_fused_self_stmt(FuncCtx *c, Node *st) {
  if (!st) return false;
  Node *t = NULL;
  int incdec = 0;                    
  switch (st->kind) {
    case ND_ASSIGN:      t = st->lhs; break;
    case ND_ADD_ASSIGN:  t = st->lhs; break;              
    case ND_SUB_ASSIGN:  t = st->lhs; break;              
    case ND_PRE_INC: case ND_POST_INC: t = st->lhs; incdec = 1;  break;
    case ND_PRE_DEC: case ND_POST_DEC: t = st->lhs; incdec = -1; break;
    default: return false;
  }
                                                                    
  if (t && t->kind == ND_DEREF) return try_fused_self_elem(c, st, t, incdec);
  if (!t || t->kind != ND_VAR || t->is_ref || t->is_global || t->ty != TY_INT) return false;
  if (slotmap_kind_of(t->offset) != SLOTK_REG) return false;         
  if (incdec != 0) {                                                   
    if (incdec > 0) slot_self_add_imm(&c->code, t->offset, 1);
    else            slot_self_sub_imm(&c->code, t->offset, 1);
    return true;
  }
  Node *r = st->rhs;
  if (!r) return false;
  if (st->kind == ND_ADD_ASSIGN || st->kind == ND_SUB_ASSIGN) {                         
    if (r->kind == ND_NUM) {
      if (st->kind == ND_ADD_ASSIGN) slot_self_add_imm(&c->code, t->offset, r->val);
      else                           slot_self_sub_imm(&c->code, t->offset, r->val);
      return true;
    }
    if (is_reg_int_var(r)) { slot_self_add_slot(&c->code, t->offset, r->offset); return true; }
                                                              
    if (st->kind == ND_ADD_ASSIGN) {
      ElemAddr eax_; Node *ix = NULL;
      if (elem_of(r, &eax_, &ix) && (!eax_.has_idx || is_pure_expr(ix))) {
        if (eax_.has_idx) gen_expr(c, ix);
        slot_elem_add_to_reg(&c->code, &eax_, t->offset);
        return true;
      }
    }
    return false;
  }
                 
  if ((r->kind == ND_ADD || r->kind == ND_SUB) && same_int_var(t, r->lhs)
      && r->rhs && r->rhs->kind == ND_NUM) {
    if (r->kind == ND_ADD) slot_self_add_imm(&c->code, t->offset, r->rhs->val);
    else                   slot_self_sub_imm(&c->code, t->offset, r->rhs->val);
    return true;
  }
                                 
  if (r->kind == ND_ADD && same_int_var(t, r->lhs) && is_reg_int_var(r->rhs)) {
    slot_self_add_slot(&c->code, t->offset, r->rhs->offset);
    return true;
  }
                                                        
  if (r->kind == ND_BITAND && r->rhs && r->rhs->kind == ND_NUM && r->lhs
      && r->lhs->kind == ND_ADD && same_int_var(t, r->lhs->lhs) && is_reg_int_var(r->lhs->rhs)) {
    slot_self_add_slot(&c->code, t->offset, r->lhs->rhs->offset);
    slot_self_and_imm(&c->code, t->offset, r->rhs->val);
    return true;
  }
                                                                        
  if (r->kind == ND_ADD && same_int_var(t, r->lhs)) {
    ElemAddr es; Node *ix = NULL;
    if (elem_of(r->rhs, &es, &ix) && (!es.has_idx || is_pure_expr(ix))) {
      if (es.has_idx) gen_expr(c, ix);
      slot_elem_add_to_reg(&c->code, &es, t->offset);
      return true;
    }
  }
                                                                       
                                                                            
                                                                                   
                                                
                                                                                  
                                                            
                                                     
                                                  
  if (r->kind == ND_CALL && r->func_index >= 0 && c->prog) {
    FuncDef *cf = &c->prog->funcs[r->func_index];
    if (!cf->is_main && !cf->ret_void && cf->ret_ty == TY_INT && cf->nargs == 1
        && !cf->param_ref[0] && cf->param_ty[0] == TY_INT
        && cf->body && cf->body->kind == ND_RETURN && !cf->body->next) {
      Node *re = cf->body->lhs;
      Node *pp = re ? inl_find_param(re, cf->param_offsets[0]) : NULL;
      if (re && pp && (re->kind == ND_ADD || re->kind == ND_SUB) && re->rhs
          && re->rhs->kind == ND_NUM && inl_is_param_leaf(re->lhs, pp)) {
        int k = (re->kind == ND_ADD) ? re->rhs->val : -re->rhs->val;
        Node *arg = r->rhs;
        if (arg && !arg->next) {
          if (same_int_var(t, arg) && arg->kind == ND_VAR) {                   
            if (k) slot_self_add_imm(&c->code, t->offset, k);
            return true;
          }
          if (arg->kind == ND_ADD && same_int_var(t, arg->lhs)) {                  
            if (is_reg_int_var(arg->rhs)) {
              slot_self_add_slot(&c->code, t->offset, arg->rhs->offset);
              if (k) slot_self_add_imm(&c->code, t->offset, k);
              return true;
            }
            if (arg->rhs->kind == ND_NUM) {
              slot_self_add_imm(&c->code, t->offset, arg->rhs->val + k);
              return true;
            }
          }
        }
      }
    }
  }
  return false;
}

                                                             
//@fn 1 cd93789ce1ee6098536a5707c4ffb61d34bb7a41c483c7b3c8e4ace54c845f8b #01265
static void error_at_node(Node *n, const char *msg) {
  if (n && n->loc) error_at(n->loc, "%s", (char *)msg);
  else error((char *)msg);
}

                                                                 
                                            
//@fn 1 426fee14a911fbe6c59b76780870257101630d2036bd69e1c5036af23af71396 #01266
static void error_at_nodef(Node *n, const char *fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  error_at_node(n, buf);
}

                                                          
//@fn 1 8cda95d348f91bfbfc51518834ac621d78d6b41e34522daccd766c168e8b31c4 #01267
static void check_ptr_target(Node *st, Node *rhs) {
  if (is_addr_expr(rhs)) return;                                                        
  if (rhs->kind == ND_NUM) return;                                                    
  if (rhs->kind == ND_APICALL) return;                                                   
                                                         
                                             
  if (rhs->kind == ND_DEREF
      && (rhs->ty == TY_INT64 || rhs->ty == TY_UINT64 || rhs->ty == TY_PTR
          || rhs->ty == TY_FUNCPTR || rhs->ty == TY_DOUBLE))
    return;
  if (rhs->kind == ND_ASSIGN) { check_ptr_target(st, rhs->rhs); return; }                          
  if ((rhs->kind == ND_PRE_INC || rhs->kind == ND_PRE_DEC || rhs->kind == ND_POST_INC || rhs->kind == ND_POST_DEC) &&
      rhs->lhs && (rhs->lhs->ty == TY_PTR || is_addr_expr(rhs->lhs)))
    return;                                                                                      
                                                           
  if (is_addr_value(rhs))
    error_at_node(st, "这个地址是 int 变量参与算术/中转算出来的（按 32 位算，高半已截断）"
                      "——请把地址先放进 int * 变量再做指针算术（例：int *t = s; t + 8）");
  error_at_node(st, "指针目标只能接「地址表达式」（&x / 字符串 / 指针变量 / 数组名 / new / 指针返回函数 / API 返回值 / 地址链）、"
                    "显式常量——这里的值只有 32 位，当指针用会指向错地方"
                    "（int 变量/形参/返回值、4 字节的 int 字段/元素里都装不下地址，请把类型声明成 int * 或 ptr）");
}

                                       
                                                             
                                                                 
                                                                              
                                                                                     
                  
                                                                              
                                                      
                                              
                                                
//@fn 1 f4235d23cfcb7cf6363e84a8df8c09cc9d68487461ca2c7d0d10abf7b557d735 #01268
static bool try_load_var_to_ecx(FuncCtx *c, Node *n, bool wide) {
  Buf *b = &c->code;
  if (!n || n->kind != ND_VAR) return false;
  if (n->is_global || n->is_ref) return false;
  if (n->ty != TY_INT) return false;
  if (slot_marked(n->offset)) return false;
  if (wide) slot_load_rcx64(b, n->offset);                           
  else      slot_load_ecx(b, n->offset);                          
  return true;
}

                                                               
                                                         
                                                                          
                                     
//@fn 1 37d625213bf8d3129b8438ea06a0f7b6c2266350e1c8b77da9ad75e8b472f1fc #01269
static int simple_int_var_off(Node *n) {
  if (!n || n->kind != ND_VAR) return -1;
  if (n->is_global || n->is_ref) return -1;
  if (n->ty != TY_INT) return -1;
  if (slot_marked(n->offset)) return -1;
  if (n->offset <= 0) return -1;
  return n->offset;
}

//@fn 1 be46ab2b3a9985ac68914467eecaa8d6a4281f57e2c56fe71cd2fc27d83e6772 #01270
static void gen_binop(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                              
                                               
                                                 
  bool addr_wide = (node->kind == ND_ADD || node->kind == ND_SUB) &&
                   (is_addr_expr(node->lhs) || is_addr_expr(node->rhs));
  bool i64_wide = expr_is_i64(node->lhs) || expr_is_i64(node->rhs);
  bool wide = addr_wide || i64_wide;
                                      
                                                                
                                                                                   
  if (wide && node->kind == ND_ADD && try_gen_elem_addr(c, node)) return;
                                                  
                                                                                  
                                                    
                                                                         
                                                            
  if (node->rhs && node->rhs->kind == ND_NUM &&
      (node->kind == ND_ADD || node->kind == ND_SUB || node->kind == ND_MUL ||
       node->kind == ND_BITAND || node->kind == ND_BITOR || node->kind == ND_BITXOR)) {
    int v = node->rhs->val;
    gen_expr(c, node->lhs);
    if (wide && !is64_value(node->lhs)) emit_movsxd_rax_eax(b);
    switch (node->kind) {
      case ND_ADD:    emit_alu_imm(b, 0, wide, v); break;
      case ND_SUB:    emit_alu_imm(b, 5, wide, v); break;
      case ND_MUL:    emit_imul_imm(b, wide, v);  break;                             
      case ND_BITAND: emit_alu_imm(b, 4, wide, v); break;                        
      case ND_BITOR:  emit_alu_imm(b, 1, wide, v); break;
      default:        emit_alu_imm(b, 6, wide, v); break;              
    }
    return;
  }
  gen_expr(c, node->lhs);
                                                 
                                                                        
                                                            
                                                                              
  if (wide && !is64_value(node->lhs)) emit_movsxd_rax_eax(b);
                                                                     
  if (!try_load_var_to_ecx(c, node->rhs, wide)) {
    emit_push_rax(b);
    gen_expr(c, node->rhs);
    if (wide) {
                                                                      
                                                                      
                                                     
                                                            
      if (is64_value(node->rhs)) emit_mov_rcx_rax(b);                                
      else emit_movsxd_rcx_eax(b);                                          
    } else emit_mov_ecx_eax(b);                    
    emit_pop_rax(b);                             
  }
                                                         
                                                  
                                                                
  bool uns = ty_uns(node->ty);
  switch (node->kind) {
    case ND_ADD: if (wide) emit_add64(b); else emit_add(b); break;
    case ND_SUB: if (wide) emit_sub64(b); else emit_sub(b); break;
                                                          
    case ND_MUL: if (i64_wide) emit_imul64(b); else emit_imul(b); break;
                                                                                
    case ND_DIV: if (i64_wide) {
                   if (uns) { emit_xor_rdx_rdx(b); emit_div64(b); }
                   else     { emit_cqo(b);          emit_idiv64(b); }
                 } else {
                   if (uns) { emit_xor_edx_edx(b); emit_div(b); }
                   else     { emit_cdq(b);          emit_idiv(b); }
                 } break;
    case ND_MOD: if (i64_wide) {
                   if (uns) { emit_xor_rdx_rdx(b); emit_div64(b); }
                   else     { emit_cqo(b);          emit_idiv64(b); }
                   emit_mov_rax_rdx64(b);
                 } else {
                   if (uns) { emit_xor_edx_edx(b); emit_div(b); }
                   else     { emit_cdq(b);          emit_idiv(b); }
                   emit_mov_eax_edx(b);
                 } break;
                                     
    case ND_BITAND: if (i64_wide) emit_and64(b); else emit_and(b); break;
    case ND_BITOR:  if (i64_wide) emit_or64(b);  else emit_or(b); break;
    case ND_BITXOR: if (i64_wide) emit_xor64(b); else emit_xor(b); break;
    case ND_SHL:    if (i64_wide) emit_shl64(b); else emit_shl(b); break;
                                                        
    case ND_SHR:    if (i64_wide) { if (uns) emit_shr64(b); else emit_sar64(b); }
                    else          { if (uns) emit_shr(b);   else emit_sar(b); }
                    break;
    default: break;
  }
}

                                           
                                                        
                                                                           
//@fn 1 39b9c01555ab8f0758f2dfe0ec0fa14309a470a792ad8919144ca8f8b9ae7314 #01271
static void emit_movq_rax_xmm0(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x7E, 0xC0}; buf_bytes(b, x, 5); }
//@fn 1 9af484f0d6e9530e282af4d3ed6a2cf27569f341e7350cf163f64c7ce93d1c49 #01272
static void emit_movq_xmm0_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xC0}; buf_bytes(b, x, 5); }
//@fn 1 13982365733bbf444367249fc2ca73b651c895c9fd6ecf97e61ab4fc1e4057eb #01273
static void emit_movq_xmm1_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xC8}; buf_bytes(b, x, 5); }
//@fn 1 947ab79b5d43e78f1ea39004f18ba8c97b4fa19a6c50820f9ca8f1ff5959c789 #01274
static void emit_movq_xmm2_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xD0}; buf_bytes(b, x, 5); }
//@fn 1 b3ecdfa92261dffe591aa9a07f78ad672d905bf821bfdf05741eafd2456f35a8 #01275
static void emit_movq_xmm3_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xD8}; buf_bytes(b, x, 5); }
//@fn 1 fdd26a0763dc39ad40e8e4afe5545dc0976835be95d25eeb947da1228b899068 #01276
static void emit_cvtsi2sd_xmm0_eax(Buf *b) { const uint8_t x[] = {0xF2, 0x0F, 0x2A, 0xC0}; buf_bytes(b, x, 4); }
//@fn 1 bbf5105af4850020e8ec9c4bfec7d85c326547da0f5c0cb604092a31f1853ee8 #01277
static void emit_cvttsd2si_eax_xmm0(Buf *b) { const uint8_t x[] = {0xF2, 0x0F, 0x2C, 0xC0}; buf_bytes(b, x, 4); }
                                                        
                                                           
                                         
//@fn 1 d25b42cad555e323ce738047f838a0a19202624ea4bd57e21265d1d48dd2296f #01278
static void emit_cvtsi2sd_xmm0_rax(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2A, 0xC0}; buf_bytes(b, x, 5); }
//@fn 1 bdf3b6b821b825554346cc6cbbcece7601908a4230d6af36e41a9cf8eb85d436 #01279
static void emit_cvttsd2si_rax_xmm0(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2C, 0xC0}; buf_bytes(b, x, 5); }
                                                                                          
//@fn 1 692bfa2f5c8398e40ca5cbf7fa34a07301aca8571d0d5f39af3960a2e9e57c39 #01280
static void emit_cvtsi2sd_xmm0_rcx(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2A, 0xC1}; buf_bytes(b, x, 5); }
//@fn 1 c4f30006403036874a41f04061c78dd6a9eb96739a1d9639283b5107e83a366b #01281
static void emit_sse_binop(Buf *b, char op) {
  switch (op) {
    case '+': { const uint8_t x[] = {0xF2, 0x0F, 0x58, 0xC1}; buf_bytes(b, x, 4); return; }                   
    case '-': { const uint8_t x[] = {0xF2, 0x0F, 0x5C, 0xC1}; buf_bytes(b, x, 4); return; }         
    case '*': { const uint8_t x[] = {0xF2, 0x0F, 0x59, 0xC1}; buf_bytes(b, x, 4); return; }         
    case '/': { const uint8_t x[] = {0xF2, 0x0F, 0x5E, 0xC1}; buf_bytes(b, x, 4); return; }         
  }
}
                                                                     
//@fn 1 6666f9fa9cace18a73f4bc06942d04aa8069c51a6bbf959f3bf3ee017558c9b1 #01282
static void emit_xorpd_xmm0_xmm1(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x57, 0xC1}; buf_bytes(b, x, 4); }
                                                                      
//@fn 1 34a8491cf19c5670cc66a6225557964e6baeb1817ccc8126e6a18f566ff0edaa #01283
static void emit_movapd_xmm1_xmm0(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x28, 0xC8}; buf_bytes(b, x, 4); }                    
//@fn 1 0ecc48bee8ab46b0db7f033c967bc827e9ebcf5a2d209b2d684c840e1be5e324 #01284
static void emit_load_dbl_at_rdx(Buf *b)   { const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x02}; buf_bytes(b, x, 4); }                    
//@fn 1 5f0802b8414e0ee18f9fdbefdfb146492e758dda5b90021de674352e0e5db75d #01285
static void emit_store_dbl_at_rdx(Buf *b)  { const uint8_t x[] = {0xF2, 0x0F, 0x11, 0x02}; buf_bytes(b, x, 4); }                    
                                                                          
                                  
//@fn 1 4e6ab582d066e4fd10bddbb44fa4acd6aabb9dd58010d737e061058f90969498 #01286
static void emit_ucomisd_xmm0_xmm1(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x2E, 0xC1}; buf_bytes(b, x, 4); }
//@fn 1 53f4f171a9508c81ce8e380a6e187e875c2275a8a08f2e4a799682cb14ee0000 #01287
static void emit_setnp_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x9B, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 196112f64a5679a798cd6ff02ddb901df6a7cf419c597632d46866aac9948f4e #01288
static void emit_setp_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x9A, 0xC0}; buf_bytes(b, x, 3); }                            
//@fn 1 7d9f7e55331e2f37cf0270825459a598e79d03430d71c8d974a823af0c31af70 #01289
static void emit_seta_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x97, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 af6bf36a2433c99e8520a8144f27166ca0d84f4fb1f3e03a2ae95fd825878e65 #01290
static void emit_setae_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x93, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 4e3536e99bb25052273b29c9c8d90a904fdde9b41055a228f032d7b9e30eb6e2 #01291
static void emit_setb_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x92, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 53c7e8a625eeff1088cf4abeb03f2efa786d3053ea09c01cf1045bc9f0276ad4 #01292
static void emit_setbe_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x96, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 6443523f4490d7244fb1760217fa85e453feb5f383534d9b9344448459b5b0fa #01293
static void emit_sete_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x94, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 b8d3a3174c838eb70053275b86cbaaa87dfb12be6e2b9847811db2b50d96cbf1 #01294
static void emit_setne_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x95, 0xC0}; buf_bytes(b, x, 3); }
//@fn 1 14b6bccb3ccf9978305a92cd912b736a1bcd8501e23cc86ee917a702f5588721 #01295
static void emit_movzx_eax_al_now(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0xC0}; buf_bytes(b, x, 3); }

                                                                        
//@fn 1 d59065cd3eb5e1c48d9c7ac95cdd86c0ce468630e8e08c62dc26b9c863d130d9 #01296
static void gen_dbl_binop(FuncCtx *c, Node *node, char op) {
  Buf *b = &c->code;
  gen_expr(c, node->lhs);
  emit_movq_rax_xmm0(b);
  emit_push_rax(b);
  gen_expr(c, node->rhs);
  emit_movq_rax_xmm0(b);
  emit_movq_xmm1_rax(b);                       
  emit_pop_rax(b);
  emit_movq_xmm0_rax(b);                       
  emit_sse_binop(b, op);
}

                                                   
                                                          
                                                                    
                                                                   
//@fn 1 408b9dfb00473ba52e06c2a89bba1b04e751c370f7853719d92d8c10f3b03ca4 #01297
static void gen_pow(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  gen_expr(c, node->lhs);                         
  emit_push_rax(b);
  gen_expr(c, node->rhs);                        
  emit_mov_ecx_eax(b);                           
  emit_pop_rax(b);                                
  int neg = new_label(c), loop = new_label(c), skip = new_label(c);
  int endloop = new_label(c), done = new_label(c);
  emit_test_ecx(b);                                 
  emit_jcc_label(c, 0x88, neg);                        
  emit_mov_edx_imm(b, 1);                           
  emit_label(c, loop);
  emit_test_ecx(b);                                 
  emit_jcc_label(c, 0x8E, endloop);                      
  emit_test_cl_1(b);                             
  emit_jcc_label(c, 0x84, skip);                        
  emit_imul_edx_eax(b);                            
  emit_label(c, skip);
  emit_imul_eax_eax(b);                             
  emit_sar_ecx_1(b);                             
  emit_jmp_label(c, loop);
  emit_label(c, endloop);
  emit_mov_eax_edx(b);                           
  emit_jmp_label(c, done);
  emit_label(c, neg);
  emit_mov_eax_imm(b, 0);                      
  emit_label(c, done);
}

                                                           
                                                                                
                                  
                                                                             
                                                                       
                                                                    
                                                                                   
                                                                             
                                                      
                                                                        
                                                                  
//@fn 1 90c9bea2eb5e826b716eaa8deb9902a60997f8a566a465db2680160a44f0c5de #01298
static void gen_dbl_cmp(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  gen_expr(c, node->lhs);
  emit_movq_rax_xmm0(b);
  emit_push_rax(b);
  gen_expr(c, node->rhs);
  emit_movq_rax_xmm0(b);
  emit_movq_xmm1_rax(b);                       
  emit_pop_rax(b);
  emit_movq_xmm0_rax(b);                       
  emit_ucomisd_xmm0_xmm1(b);
  if (node->kind == ND_EQ || node->kind == ND_NE) {
    const uint8_t movzx_ecx_al[] = {0x0F, 0xB6, 0xC8};                         
    const uint8_t and_eax_ecx[] = {0x21, 0xC8};                        
    const uint8_t or_eax_ecx[]  = {0x09, 0xC8};                        
    if (node->kind == ND_EQ) {
      emit_setnp_al(b);                                           
      buf_bytes(b, movzx_ecx_al, 3);
      emit_sete_al(b);                                     
      buf_bytes(b, and_eax_ecx, 2);                                       
    } else {
      emit_setp_al(b);                                                  
      buf_bytes(b, movzx_ecx_al, 3);
      emit_setne_al(b);                                      
      buf_bytes(b, or_eax_ecx, 2);                                                  
    }
    emit_movzx_eax_al(b);
    return;
  }
  switch (node->kind) {
    case ND_LT: emit_setb_al(b);  break;            
    case ND_LE: emit_setbe_al(b); break;                     
    case ND_GT: emit_seta_al(b);  break;            
    case ND_GE: emit_setae_al(b); break;                     
    default: break;
  }
                                                                           
                                                                   
  if (node->kind == ND_LT || node->kind == ND_LE) {
    const uint8_t movzx_ecx_al[] = {0x0F, 0xB6, 0xC8};
    const uint8_t and_eax_ecx[] = {0x21, 0xC8};
    buf_bytes(b, movzx_ecx_al, 3);                                      
    emit_setnp_al(b);                                            
    buf_bytes(b, and_eax_ecx, 2);                       
  }
  emit_movzx_eax_al(b);
}

                                                              
//@fn 1 7433ddf08da0f891a8bcbeb7bd39f84e42f19ac543dc745674426e0c75d31057 #01299
static void gen_dbl_neg(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  gen_expr(c, node->lhs);                              
  emit_movq_rax_xmm0(b);                                  
  size_t nr = note_dblref(c, -0.0);                                  
  buf_bytes(b, (const uint8_t[]){0xF2, 0x0F, 0x10, 0x0D}, 4);                                   
  note_dbluse(c, nr, c->code.len);
  buf_u32(b, 0);
  emit_movq_xmm0_rax(b);                               
  emit_xorpd_xmm0_xmm1(b);                       
}

                                                                      
                                                  
                                                  
//@fn 1 f9dc9747274d8b5e991d7c1a48ddead17168bf0d9fbdb832c7756d6e93c26a04 #01300
static void gen_cmp_flags(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                                                  
  bool wide = is64_value(node->lhs) || is64_value(node->rhs);
                                    
                                                                             
                                                                  
                                                 
                                                                      
                                                   
                                                                   
  if (!wide) {
    int loff = simple_int_var_off(node->lhs);
    if (loff >= 0) {
      if (node->rhs && node->rhs->kind == ND_NUM) {
        if (slot_cmp_slot_imm(b, loff, node->rhs->val)) return;                                   
      } else {
        int roff = simple_int_var_off(node->rhs);
        if (roff >= 0 && slot_cmp_slots(b, loff, roff)) return;                       
      }
    }
  }
  gen_expr(c, node->lhs);
                                                         
                                                                  
  if (wide && !is64_value(node->lhs)) emit_movsxd_rax_eax(b);
                                                               
  if (node->rhs && node->rhs->kind == ND_NUM) {
    emit_alu_imm(b, 7, wide, node->rhs->val);
    return;
  }
                                                             
  if (try_load_var_to_ecx(c, node->rhs, wide)) {
    if (wide) emit_cmp64(b);
    else emit_cmp(b);
    return;
  }
  emit_push_rax(b);
  gen_expr(c, node->rhs);
                                                                       
                                     
  if (!wide) emit_mov_ecx_eax(b);                                     
  else if (is64_value(node->rhs)) emit_mov_rcx_rax(b);                            
  else emit_movsxd_rcx_eax(b);
  emit_pop_rax(b);
  if (wide) emit_cmp64(b);
  else emit_cmp(b);
}

                                                          
                                                               
                                                          
                                         
//@fn 1 8def9380c610026b0d5f5150593731a5ca79e6fef70724e7b6e5bd7a5338cc8b #01301
static bool cmp_is_uns(Node *n) { return n && ty_uns(n->elem_ty); }
//@fn 1 c90918431d64fca6d7315f360d9b8978ccba0686fb7fee42ef76bdd1d3b40596 #01302
static int setcc_of(Node *n) {
  if (!n) return 0;
  bool uns = cmp_is_uns(n);
  switch (n->kind) {
    case ND_EQ: return 0x94;        
    case ND_NE: return 0x95;         
    case ND_LT: return uns ? 0x92 : 0x9C;               
    case ND_LE: return uns ? 0x96 : 0x9E;                
    case ND_GT: return uns ? 0x97 : 0x9F;               
    case ND_GE: return uns ? 0x93 : 0x9D;                
    default: return 0;
  }
}

//@fn 1 f033cbaba0c91aaae65071d7d273d248ce19fbdc03ae8f4e93de76cb36b83492 #01303
static void gen_cmp(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  gen_cmp_flags(c, node);
  int cc = setcc_of(node);
  if (cc) emit_setcc(b, (uint8_t)cc);
  emit_movzx_eax_al(b);
}

                                                      
                                              
                                                                               
                                                                     
                                                              
                                         
                                                                     
                                                
                                        
                              
                                                
                                                        
                                                         
                                                        
//@fn 1 26cdd11900b57728923f9e0d17dce7468c98faee716db7001bdce888eba2f5f5 #01304
static bool rev_leaf_ok(FuncCtx *c, Node *n) {
  (void)c;
  if (!n) return false;
  if (n->kind == ND_NUM) return true;
  if (n->kind == ND_VAR) {
    if (n->is_global) return true;                                           
    return slotmap_slot_needs_load(n->offset) == 0;
  }
  return false;
}
//@fn 1 7dd5f38441704db7f408614e31ed9d295d86be6aa0692d54ccf0c55abf4d3764 #01305
static bool rev_cond_ok(FuncCtx *c, Node *cond) {
  if (!cond) return true;                                                    
  int k = cond->kind;
  if (k == ND_LT || k == ND_GT || k == ND_LE || k == ND_GE || k == ND_EQ || k == ND_NE)
    return rev_leaf_ok(c, cond->lhs) && rev_leaf_ok(c, cond->rhs);
  return false;
}

//@fn 1 280a12a5226ff94b1029a0cdad5b4d877b39d757b1b2a8783c8dd93fbf10412f #01306
static bool try_gen_cmp_branch(FuncCtx *c, Node *cond, bool jump_if_false, int label) {
  Buf *b = &c->code;
  if (!cond) return false;
                                                                          
  if (cond->kind == ND_NOT) {
    Node *in = cond->lhs;
    if (!in) return false;
    gen_expr(c, in);
    if (is64_value(in)) emit_test64(b); else emit_test(b);
    emit_jcc_label(c, jump_if_false ? 0x85 : 0x84, label);
    return true;
  }
  if (!setcc_of(cond)) return false;
  if (expr_is_dbl(cond->lhs) || expr_is_dbl(cond->rhs)) return false;
  gen_cmp_flags(c, cond);
  int cc = setcc_of(cond);
  int jcc;
  bool uns = cmp_is_uns(cond);
  if (jump_if_false) {
                                                       
    switch (cond->kind) {
      case ND_EQ: jcc = 0x85; break;                                                 
      case ND_NE: jcc = 0x84; break;                                                
      case ND_LT: jcc = uns ? 0x83 : 0x8D; break;                                            
      case ND_GE: jcc = uns ? 0x82 : 0x8C; break;                                            
      case ND_LE: jcc = uns ? 0x87 : 0x8F; break;                                            
      default:    jcc = uns ? 0x86 : 0x8E; break;                                            
    }
  } else {
    jcc = cc - 0x10;                                                                  
  }
  emit_jcc_label(c, (uint8_t)jcc, label);
  return true;
}

                                                           
//@fn 1 f4338468d78cfb2668025de0eafb55ebec5c56581d62b750ab335f9bdd31d0e3 #01307
static void gen_logand(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  int f = new_label(c), end = new_label(c);
  gen_expr(c, node->lhs);
  if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
  emit_jcc_label(c, 0x84, f);                 
  gen_expr(c, node->rhs);
  if (is64_value(node->rhs)) emit_test64(b); else emit_test(b);
  emit_jcc_label(c, 0x84, f);                 
  emit_mov_eax_imm(b, 1);
  emit_jmp_label(c, end);
  emit_label(c, f);
  emit_mov_eax_imm(b, 0);
  emit_label(c, end);
}

                                                         
//@fn 1 942a2c409f1371007fc2f47b54fee20244a3eee2ef43feb19f5cf3971eff43e2 #01308
static void gen_logor(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  int t = new_label(c), end = new_label(c);
  gen_expr(c, node->lhs);
  if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
  emit_jcc_label(c, 0x85, t);                 
  gen_expr(c, node->rhs);
  if (is64_value(node->rhs)) emit_test64(b); else emit_test(b);
  emit_jcc_label(c, 0x85, t);                 
  emit_mov_eax_imm(b, 0);
  emit_jmp_label(c, end);
  emit_label(c, t);
  emit_mov_eax_imm(b, 1);
  emit_label(c, end);
}

                          
                                                    
                                                
  
                                                           
                                                           
                                                      
                                                     
                            
                                                        
                                                              
                                                            
//@fn 1 cb26bd1da4f0aa9ee898b3b0a0e289782936024d295bb43ad44f8696e423ca79 #01309
static bool is_call_free(Node *n) {
  if (!n) return true;
  switch (n->kind) {
    case ND_NUM: case ND_DBL: case ND_STR: case ND_VAR:
    case ND_DEREF: case ND_ADDR: case ND_FUNC_ADDR:
      return true;
    case ND_ADD: case ND_SUB: case ND_MUL:
    case ND_BITAND: case ND_BITOR: case ND_BITXOR: case ND_SHL: case ND_SHR:
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE: case ND_GT: case ND_GE:
    case ND_LOGAND: case ND_LOGOR:
      return is_call_free(n->lhs) && is_call_free(n->rhs);
    case ND_NEG: case ND_NOT: case ND_BITNOT: case ND_I2D: case ND_D2I:
    case ND_CAST:                                           
      return is_call_free(n->lhs);
    default: return false;
  }
}

                                                                          
                                                               
                                                                    
                                                                             
                                                                                       
                                                                        
                                                                          
                                                                 
                                                                    
                                                    
                                                                       
                                                                          
                                                                                          
                                                     
                                                                                  
                                                                     
                                         
                                             
                                                                     
                                                       
                                                    
                                                                
                                                               
                         
                                                                           
                                                  
                                                                
                                                                 
                                                        
                                                           
                                                          
                                               
                                                                
//@fn 1 54815b53ecdad96a1837c316d95f06a2c04d7ab3c48900c552126e7c460e2b25 #01310
static bool try_gen_arg_to_rcx(FuncCtx *c, Node *a) {
  Buf *b = &c->code;
  if (!a || expr_is_dbl(a)) return false;
                                                      
  if (a->kind == ND_VAR && !a->is_global && !a->is_ref && a->ty == TY_INT && !slot_marked(a->offset)) {
    slot_load_rcx64(b, a->offset);
    return true;
  }
                                                                  
                                                                            
  if (!a->lhs || !a->rhs) return false;
  if (a->kind != ND_ADD && a->kind != ND_SUB && a->kind != ND_BITAND &&
      a->kind != ND_BITOR && a->kind != ND_BITXOR) return false;
  if (!is_call_free(a)) return false;                            
  int lo = simple_int_var_off(a->lhs);
  int lo2 = simple_int_var_off(a->rhs);
  if (lo < 0 || lo2 < 0) return false;
  slot_load_ecx(b, lo);                                               
  slot_load_eax(b, lo2);                                               
  switch (a->kind) {
    case ND_ADD:    emit_add_ecx_eax(b); break;
    case ND_SUB:    emit_sub_ecx_eax(b); break;
    case ND_BITAND: emit_and_ecx_eax(b); break;
    case ND_BITOR:  emit_or_ecx_eax(b);  break;
    default:        emit_xor_ecx_eax(b); break;               
  }
  return true;
}

                                                            
                                                                               
                                                              
                                               
                                                   
                                                                   
                                                                             
                                                                                 
                                                            
                                                  
                                                                     
                                                                  
                                                                         
                                                              
                                                                    
                                          
                                                                 
                                                                 
                                                        
                                                 
                                                    
                                                         
//@fn 1 5a73d3b60f81135db58b63923592f5e0a0f95ab513f879ac78b93b0baad6d284 #01311
static bool inl_is_param_leaf(Node *n, Node *param) { return n && n->kind == ND_VAR && n == param; }

                                   
//@fn 1 8832a21c70132753418f999d801facd08bf3d4cb624059f7e07fa42870d492c3 #01312
static Node *inl_find_param(Node *n, int off) {
  if (!n) return NULL;
  if (n->kind == ND_VAR && n->offset == off) return n;
  Node *r;
  if ((r = inl_find_param(n->lhs, off))) return r;
  if ((r = inl_find_param(n->rhs, off))) return r;
  if ((r = inl_find_param(n->els, off))) return r;
  return NULL;
}

                             
//@fn 1 ee7c17d74338723c95de631544287534c3869e769ee3d40cb188e86bd726b2bd #01313
static bool inl_body_ok(Node *e, Node *param) {
  if (!e || !param) return false;
  if (inl_is_param_leaf(e, param)) return true;                                  
  if ((e->kind == ND_ADD || e->kind == ND_SUB) && e->lhs && e->rhs &&                     
      inl_is_param_leaf(e->lhs, param) && e->rhs->kind == ND_NUM)
    return true;
  return false;
}

                                          
                                                                        
                                                             
//@fn 1 df4a4f01d98a5fe1ee2b668ec2915abd4d6b3b52ae5bb97f7e14531fc9a814f0 #01314
static void inl_emit_on_eax(FuncCtx *c, Node *e) {
  if (e->kind == ND_VAR) return;                                             
  int v = e->rhs->val;
  if (e->kind == ND_ADD) emit_alu_imm(&c->code, 0, false, v);
  else                   emit_alu_imm(&c->code, 5, false, v);
}

//@fn 1 1678a9fe4ccc84ab69779c019b8e4d18d21988b2847eddfe3ef2284c59f00278 #01315
static bool try_inline_call(FuncCtx *c, Node *node) {
  if (!c->prog || node->func_index < 0) return false;                        
  if (node->is_void || node->ty != TY_INT) return false;                                         
  FuncDef *cf = &c->prog->funcs[node->func_index];
  if (cf->is_main || cf->ret_void || cf->ret_ty != TY_INT) return false;
  if (cf->nargs != 1 || cf->param_ref[0] || cf->param_ty[0] != TY_INT) return false;
  if (!cf->body || cf->body->kind != ND_RETURN || cf->body->next) return false;                 
  Node *ret_e = cf->body->lhs;
  if (!ret_e || expr_is_dbl(ret_e)) return false;
  Node *args[4]; int n = 0;
  for (Node *a = node->rhs; a; a = a->next) args[n++] = a;
  if (n != 1) return false;
  if (expr_is_dbl(args[0]) || !is_call_free(args[0])) return false;
  Node *param = inl_find_param(ret_e, cf->param_offsets[0]);
  if (!inl_body_ok(ret_e, param)) return false;                              
  gen_expr(c, args[0]);                                                   
  inl_emit_on_eax(c, ret_e);                                                   
  return true;                                                       
}

                                                                              
static void gen_call_many(FuncCtx *c, Node *node, Node **args, int n);

//@fn 1 f0a69b8c5300cd9f4dac350c45fa2ee4ca92aef45f8d9c82827706fc32ef4083 #01316
static void gen_call(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                          
  Node *args[FUNC_MAX_ARGS];
  int n = 0;
  for (Node *a = node->rhs; a; a = a->next) args[n++] = a;
                                                   
                                                                   
                                                  
                                                    
                                                         
  if (node->func_index < 0 && node->fp_tmp > 0) {
    gen_expr(c, node->lhs);                                        
    slot_store_rax64(b, node->fp_tmp);
  }
                                                                            
                                                          
                                                                        
                                                                            
                                           
                                                                             
                                                        
    
                                                      
                                                
                                                                        
                                                                   
                                                 
                                                                   
                                                             
                      
                                                                     
                                       
                                                              
                                                                
                                                                        
                                            
  if (node->func_index >= 0 && c->prog) {
    FuncDef *cf = &c->prog->funcs[node->func_index];
                                                          
                                                               
    int arg0 = (cf->ret_ty == TY_STRUCT) ? 1 : 0;
    for (int i = arg0; i < n; i++) {
      int pi = i - arg0;
      if (pi >= cf->nargs) break;
      Node *a = args[i];
      bool by_addr = cf->param_ref[pi] || cf->param_ty[pi] == TY_PTR || cf->param_ty[pi] == TY_FUNCPTR;
                                                                      
                                                     
                                                     
                                                                     
      Node *chk = a;
      if (chk->kind == ND_I2D && chk->lhs) chk = chk->lhs;
                                                                                  
      bool arg_is_addr = (is_addr_value(chk) || is_addr_expr(chk)) && !addr_diff_is_scalar(chk);
      if (by_addr && !arg_is_addr && a->kind != ND_NUM && a->kind != ND_APICALL) {
        if (flint_strict)
          error_at_nodef(node, "[E-T1-INTTOPTR] 实参只有 32 位（int 值），而第 %d 个形参是指针"
                               "——传进去的只有低 32 位，被调方当指针用会指向错地方。"
                               "请传地址（&x / 指针变量 / 数组名 / new / API 返回值），或把形参改成 int"
                               "（-strict 诊断）", pi + 1);
        error_at_nodef(node, "地址形参需要指针——函数 '%s' 的第 %d 个形参收地址，实参却是整数/值"
                             "（要传地址请写 &x，或把形参改成值类型）", cf->name, pi + 1);
      }
      if (!by_addr && arg_is_addr) {
        if (flint_strict && ty_is32(cf->param_ty[pi]))
          error_at_nodef(node, "[E-STRICT-WIDTH] 实参是**地址值**（64 位），而第 %d 个形参声明成 int/uint_32"
                               "（4 字节语义）⇒ 高 32 位会被丢掉（SPEC 记的 T1 遗留边界）。"
                               "请把形参声明成 int *（-strict 诊断）", pi + 1);
        if (ty_isint(cf->param_ty[pi]) || cf->param_ty[pi] == TY_DOUBLE)
          error_at_nodef(node, "地址值不能装进 int 形参——函数 '%s' 的第 %d 个形参是值类型"
                               "（int/char/int_64/uint_*/double），实参却是指针/地址"
                               "（请先解引用 *p，或把形参改成指针类型）", cf->name, pi + 1);
      }
    }
  }
                                                                                 
                                                          
                                                                       
  if (n > 4) { gen_call_many(c, node, args, n); return; }
             
                                                          
                                                    
                                                                                           
                                 
                                                                              
                                      
                                                                            
                                            
                                                                 
                                                                
                                                           
                                                            
                                                         
  if (try_inline_call(c, node)) return;
  bool arg1_direct = (n == 1) && !expr_is_dbl(args[0]) && is_call_free(args[0]);
                                           
                                                              
                                                               
                                                         
  if (arg1_direct) {
                                         
    if (!try_gen_arg_to_rcx(c, args[0])) {
      gen_expr(c, args[0]);
      emit_mov_rcx_rax(b);                            
    }
  } else {
    for (int i = n - 1; i >= 0; i--) {
      gen_expr(c, args[i]);
                                                                
      if (expr_is_dbl(args[i])) emit_movq_rax_xmm0(b);
      emit_push_rax(b);
    }
  }
                 
                                                                      
                                                         
                          
  bool has_dbl = false;
  for (int i = 0; i < n; i++) if (expr_is_dbl(args[i])) has_dbl = true;
  if (arg1_direct) {
                                                         
  } else if (!has_dbl) {
    if (n > 0) emit_pop_rcx(b);
    if (n > 1) emit_pop_rdx(b);
    if (n > 2) emit_pop_r8(b);
    if (n > 3) emit_pop_r9(b);
  } else {
    for (int i = 0; i < n; i++) {
      emit_pop_rax(b);                                               
      if (expr_is_dbl(args[i])) {
        if (i == 0)      emit_movq_xmm0_rax(b);
        else if (i == 1) emit_movq_xmm1_rax(b);
        else if (i == 2) emit_movq_xmm2_rax(b);
        else             emit_movq_xmm3_rax(b);
      } else {
        emit_arg_rax_to_gp(b, i, args[i]);                              
      }
    }
  }
                                             
                                                        
                                                               
                                                         
                                                                   
                                                         
  int pad = 0;
  if (g_rspm == 8) { pad = 8; }                                 
  else if (g_rspm != 0)
    error("内部 rsp 状态异常（FLINT 函数调用点 rsp≡%d，应 0 或 8）——压栈未配对，改 codegen", g_rspm);
                                                             
                                                           
                                                           
  int total = 32 + pad;
  emit_sub_rsp(b, total);
  slotmap_note_call();                                        
  if (node->func_index < 0) {
                                                            
                                                       
                                                      
                                                                         
    Node *tv = node->lhs;                                       
    if (!tv)
      error("内部错误：间接调用节点缺少函数指针目标");
                                                          
                                                                       
    if (tv->kind == ND_VAR && !tv->is_global) slot_load_rax64(b, tv->offset);                    
    else if (node->fp_tmp > 0) slot_load_rax64(b, node->fp_tmp);                         
    else error("内部错误：间接调用节点缺少函数指针目标（既不是变量也没有暂存槽）");
    st_call(); st_ins();
    buf_byte(b, 0xFF);
    buf_byte(b, 0xD0);                                      
  } else {
    st_call(); st_ins();
    buf_byte(b, 0xE8);
    note_ext(c, node->func_index);
    buf_u32(b, 0);
  }
  emit_add_rsp(b, total);                                             
            
}

                                                              
                                                                                
                                                                  
                                                             
//@fn 1 67bb15162416166a0176f12c4f9d4d5c3104a9588259bd335e21c9ebac8bd063 #01317
static void emit_store_rax_rsp(Buf *b, int off) {
  if (off <= 127) {
                                            
    const uint8_t x[] = {0x48, 0x89, 0x44, 0x24, (uint8_t)off};
    buf_bytes(b, x, 5);
  } else {
                                                 
    const uint8_t x[] = {0x48, 0x89, 0x84, 0x24};
    buf_bytes(b, x, 4);
    buf_u32(b, (uint32_t)off);
  }
}

                                           
                                                                                 
                                                            
                                                    
                                                          
//@fn 1 b7c4555740cbf26476e0bf43c8d5d4398b4c9c4b9228218b9ad87bd169382b0b #01318
static void emit_load_rbp_pos(Buf *b, int disp, int kind) {
  if (kind == 2) {
    const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x85};
    buf_bytes(b, x, 4);
  } else if (kind == 1) {
    const uint8_t x[] = {0x48, 0x8B, 0x85};
    buf_bytes(b, x, 3);
  } else {
    const uint8_t x[] = {0x8B, 0x85};
    buf_bytes(b, x, 2);
  }
  buf_u32(b, (uint32_t)disp);
}

                                                                                 
                                                                                
                                                               
                                                      
                                                                       
                                                              
//@fn 1 3cc5852a4379ecdae314cb91779564daabbc44d5ed01a8fbfabd664baebb4c63 #01319
static void gen_call_many(FuncCtx *c, Node *node, Node **args, int n) {
  Buf *b = &c->code;
                                                              
                                                     
  if (node->func_index < 0 && node->fp_tmp > 0) {
    gen_expr(c, node->lhs);
    slot_store_rax64(b, node->fp_tmp);
  }
                                                    
  if (g_rspm != 0 && g_rspm != 8)
    error("内部 rsp 状态异常（多参调用入口 rsp≡%d，应 0 或 8）——压栈未配对，改 codegen", g_rspm);
  int total = 32 + (n - 4) * 8;
  total = (total + 15) / 16 * 16;                                      
  if (g_rspm == 8) total += 8;                                                      
  emit_sub_rsp(b, total);
                                                               
  for (int i = n; i >= 5; i--) {
    gen_expr(c, args[i - 1]);
    if (expr_is_dbl(args[i - 1])) emit_movq_rax_xmm0(b);                          
    emit_store_rax_rsp(b, 32 + (i - 5) * 8);
  }
                                                         
  for (int i = 4; i >= 1; i--) {
    gen_expr(c, args[i - 1]);
    if (expr_is_dbl(args[i - 1])) emit_movq_rax_xmm0(b);
    emit_push_rax(b);
  }
  {
    for (int i = 1; i <= 4; i++) {
      emit_pop_rax(b);
      if (expr_is_dbl(args[i - 1])) {
        if (i == 1)      emit_movq_xmm0_rax(b);
        else if (i == 2) emit_movq_xmm1_rax(b);
        else if (i == 3) emit_movq_xmm2_rax(b);
        else             emit_movq_xmm3_rax(b);
      } else {
        emit_arg_rax_to_gp(b, i - 1, args[i - 1]);                            
      }
    }
  }
                                                 
  rsp_assert_ok("hlc 多参调用发射");
  slotmap_note_call();
  if (node->func_index < 0) {
                                                       
    Node *tv = node->lhs;
    if (!tv)
      error("内部错误：间接调用节点缺少函数指针目标");
    if (tv->kind == ND_VAR) slot_load_rax64(b, tv->offset);
    else if (node->fp_tmp > 0) slot_load_rax64(b, node->fp_tmp);                 
    else error("内部错误：间接调用节点缺少函数指针目标（既不是变量也没有暂存槽）");
    st_call(); st_ins();
    buf_byte(b, 0xFF);
    buf_byte(b, 0xD0);                                            
  } else {
    st_call(); st_ins();
    buf_byte(b, 0xE8);
    note_ext(c, node->func_index);
    buf_u32(b, 0);
  }
  emit_add_rsp(b, total);                                                   
}

                                                                           
static void apicall_tail(FuncCtx *c, int api_index, int total);

                              
                                                               
                                                               
                                                         
                                                       
                                                                   
                                                        
                                                                    
                                                                    
                                                       
                                               
//@fn 1 2b34fd00be49d3627b0adc2e570b83f810a6ef778503d311d2bacc26ea1d26e0 #01320
static void gen_apicall(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                
                                                      
                    
  if (g_rspm != 0 && g_rspm != 8)
    error("内部 rsp 状态异常（API 调用入口 rsp≡%d，应 0 或 8）——压栈未配对，改 codegen", g_rspm);
  Node *args[API_MAX_ARGS];                                            
  int n = 0;
  for (Node *a = node->rhs; a; a = a->next) args[n++] = a;
                                                                  
  int total = 32;
  if (n > 4) {
    total = 32 + (n - 4) * 8;
    total = (total + 15) / 16 * 16;
  }
                                                        
                                                             
                                          
  if (g_rspm == 8) total += 8;
  emit_sub_rsp(b, total);
                                                      
  for (int i = n; i >= 5; i--) {
    gen_expr(c, args[i - 1]);
    if (expr_is_dbl(args[i - 1])) emit_movq_rax_xmm0(b);
    emit_store_rax_rsp(b, 32 + (i - 5) * 8);
  }
                                     
                                                        
                                                                                 
                                                                         
                                                                         
  int regs = n > 4 ? 4 : n;
                                                                    
                                                    
                                                                        
                                                                               
  for (int i = regs; i >= 1; i--) {
    gen_expr(c, args[i - 1]);
    if (expr_is_dbl(args[i - 1])) emit_movq_rax_xmm0(b);                               
    emit_push_rax(b);
  }
  int xi_used = 0;
  {
    for (int i = 1; i <= regs; i++) {
      emit_pop_rax(b);                               
      if (expr_is_dbl(args[i - 1])) {
        if (i == 1)      { emit_movq_xmm0_rax(b); }
        else if (i == 2) { emit_movq_xmm1_rax(b); }
        else if (i == 3) { emit_movq_xmm2_rax(b); }
        else             { emit_movq_xmm3_rax(b); }
        xi_used++;
      } else {
        emit_arg_rax_to_gp(b, i - 1, args[i - 1]);                            
      }
    }
  }
                                                                           
                                                                              
    if (xi_used > 0) { const uint8_t mov_al[] = {0xB0, (uint8_t)xi_used}; buf_bytes(b, mov_al, 2); }
    apicall_tail(c, node->api_index, total);
}

                                                       
                                                    
//@fn 1 b63572199d5bb6c0dd192b03c45cc2d8d7caa0035f0fdea11bfa7c92a2a8e725 #01321
static void apicall_tail(FuncCtx *c, int api_index, int total) {
  Buf *b = &c->code;
  rsp_assert_ok("FF15 API 发射");                                            
  slotmap_note_call();                                        
  buf_byte(b, 0xFF);
  buf_byte(b, 0x15);
  if (c->napicalls == c->apicalls_cap) {
    size_t cap = c->apicalls_cap ? c->apicalls_cap * 2 : 8;
    ApiCallRef *ar = realloc(c->apicalls, cap * sizeof(*ar));
    if (!ar) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->apicalls = ar;
    c->apicalls_cap = cap;
  }
  ApiCallRef *ar = &c->apicalls[c->napicalls++];
  ar->off = c->code.len;               
  ar->api = api_index;
  buf_u32(b, 0);                             
  emit_add_rsp(b, total);
}

                                                                   
                                                
                                                
                                                               
                                                      
                                                                
                                                          
//@fn 1 b79cc86aced4f50aaa29e33f00e5b01b460735a21f055dfffca5bd6ac8a1fee7 #01322
static void emit_virtual_free(FuncCtx *c, int api_free) {
  Buf *b = &c->code;
  emit_push_rax(b);                                  
  emit_mov_eax_imm(b, 0);
  emit_push_rax(b);                               
  emit_mov_eax_imm(b, 0x8000);                       
  emit_push_rax(b);                           
  emit_sub_rsp(b, 40);                                                               
  emit_pop_rcx(b);
  emit_pop_rdx(b);
  emit_pop_r8(b);
  apicall_tail(c, api_free, 40);                                         
}

                                                
                                                                           
                                                             
                                               
                                                              
                                               
//@fn 1 f2debdea04748b61980f0e887750e8ae13b25453ed27edf2e15639ed762b5ec6 #01323
static bool is_direct_var(Node *n) {
  return n && n->kind == ND_VAR && !n->is_ref && !n->is_global;
}

                
                                                   
                                                                  
                                      
                                                   
//@fn 1 7dab60ed5e98bbd223521c190ac024964dd614cb0e1371948405a714af7ba790 #01324
static void gen_lvalue_addr(FuncCtx *c, Node *lv) {
  Buf *b = &c->code;
  if (lv->kind == ND_DEREF) { gen_expr(c, lv->lhs); return; }
  if (lv->is_global) { emit_lea_g(c, lv->offset); return; }                            
  if (lv->is_ref) slot_load_rax64(b, lv->offset);                         
  else slot_lea_rax(b, lv->offset);
}

                                                         
                                          
//@fn 1 2a1a88e2d9f5d5fcd7340f3b20deca71eef1df295f4e8c160819a55ab69c78d5 #01325
static void gen_cast(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
      gen_expr(c, node->lhs);
      bool from_dbl = expr_is_dbl(node->lhs);
      bool from_i64 = expr_is_i64(node->lhs);
      if (node->ty == TY_PTR) return;                                         
      if (node->ty == TY_DOUBLE) {
                                                         
        int sty_d = expr_ty_of(node->lhs);
        if (from_dbl) return;                                                        
        if (sty_d == TY_UINT64) {
                                                               
                                                                                
          int l_pos = new_label(c);
          int l_done = new_label(c);
          const uint8_t t_rax[] = {0x48, 0x85, 0xC0};                          
          const uint8_t mv_rcx[] = {0x48, 0x89, 0xC1};                        
          const uint8_t shr_rcx[] = {0x48, 0xD1, 0xE9};                     
          const uint8_t and_one[] = {0x48, 0x83, 0xE0, 0x01};               
          const uint8_t or_rax[] = {0x48, 0x09, 0xC1};                       
          const uint8_t add_self[] = {0xF2, 0x0F, 0x58, 0xC0};                    
          buf_bytes(b, t_rax, 3);
          emit_jcc_label(c, 0x89, l_pos);                                    
          buf_bytes(b, mv_rcx, 3);
          buf_bytes(b, shr_rcx, 3);
          buf_bytes(b, and_one, 4);
          buf_bytes(b, or_rax, 3);
          emit_cvtsi2sd_xmm0_rcx(b);
          buf_bytes(b, add_self, 4);
          emit_jmp_label(c, l_done);
          emit_label(c, l_pos);
          emit_cvtsi2sd_xmm0_rax(b);
          emit_label(c, l_done);
          return;
        }
        if (sty_d == TY_UINT32) { emit_u2l(b); emit_cvtsi2sd_xmm0_rax(b); return; }                             
        if (from_i64) emit_cvtsi2sd_xmm0_rax(b);                                          
        else emit_cvtsi2sd_xmm0_eax(b);                                                                        
        return;
      }
                                                             
                                                                            
                                          
      if (node->ty == TY_UINT64) {
        if (from_dbl) { emit_cvttsd2si_rax_xmm0(b); return; }                                                
        if (!from_i64) {
          if (ty_uns(expr_ty_of(node->lhs))) emit_u2l(b);
          else emit_movsxd_rax_eax(b);
        }
        return;
      }
      if (node->ty == TY_INT64) {
        if (from_dbl) emit_cvttsd2si_rax_xmm0(b);                                               
                                                                                  
                                                         
        else if (!from_i64) {
          if (ty_uns(expr_ty_of(node->lhs))) emit_u2l(b);
          else emit_movsxd_rax_eax(b);                                                      
        }
        return;
      }
                                                                      
      if (node->ty == TY_UINT8) { emit_movzx_eax_al(b); return; }
      if (node->ty == TY_CHAR) { emit_movzx_eax_al(b); return; }                                        
                                                                                
      if (from_dbl) emit_cvttsd2si_eax_xmm0(b);                                             
      else if (from_i64) emit_l2i(b);                                                                        
                                                                 
      return;
}

                                                                          
                                                                    
//@fn 1 50196a5fca8c41ab63f0ed4f0ee2d2f4024957bad766f2cfe3100a6d8472a72e #01326
static void gen_str_literal(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                               
                                                
      const uint8_t lea[] = {0x48, 0x8D, 0x05};
      buf_bytes(b, lea, 3);
      StrRef *r = note_strref(c);
      r->off = c->code.len;               
      r->str = node->str;
      r->len = node->str_len;
      r->str_off = 0;
      buf_u32(b, 0);               
}

                                                            
//@fn 1 9d8db32513d8990800ec6cf32fa28dc8005ef35de520c8c1369186a20299c260 #01327
static void gen_var_read(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                               
      if (node->is_global) {
        int gi = node->offset;
        if (node->ty == TY_ARR || node->ty == TY_STRUCT) { emit_lea_g(c, gi); return; }              
        if (node->ty == TY_DOUBLE) { emit_load_gdbl(c, gi); return; }                                        
        if (ty_is8(node->ty)) { emit_load_gbyte(c, gi); return; }                                                
        if (node->ty == TY_PTR) { emit_load_g64(c, gi); return; }                                
                                                                 
                                                                     
        emit_load_g64(c, gi);
        return;
      }
                                                            
      if (node->ty == TY_ARR || node->ty == TY_STRUCT) {
        if (node->is_ref) slot_load_rax64(b, node->offset);
        else slot_lea_rax(b, node->offset);
        return;
      }
      if (node->is_ref) {
                                                  
                                                                    
        if (node->ty == TY_DOUBLE) {
          slot_load_rax64(b, node->offset);
          emit_mov_rdx_rax(b);
          emit_load_dbl_at_rdx(b);                
          return;
        }
        slot_load_rax64(b, node->offset);
        emit_deref_eax(b);                      
        return;
      }
                                                      
                                                           
      if (node->ty == TY_PTR || node->ty == TY_FUNCPTR) {
                                                   
        slot_load_rax64(b, node->offset);
        return;
      }
      if (ty_is8(node->ty)) {
                                                           
                                           
        slot_load_byte(b, node->offset);
        return;
      }
      if (node->ty == TY_DOUBLE) {                                      
        slot_load_dbl(b, node->offset);
        return;
      }
                                                                           
                                     
      if (ty_is64(node->ty)) {
        slot_load_rax64(b, node->offset);
        return;
      }
                                             
                                                            
                                             
      slot_load_eax(b, node->offset);                      
}

                                                   
//@fn 1 bd0aa15735aaef848606e5b4facea9de30ddac16ddfd813980392a82adbfbb4b #01328
static void gen_deref(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
      gen_expr(c, node->lhs);                       
                                                                       
                                                        
      if (node->ty == TY_PTR) emit_deref_rax64(b);
                                                          
                                                                    
      else if (node->ty == TY_FUNCPTR) emit_deref_rax64(b);
                                                                            
                                     
      else if (ty_is64(node->ty)) emit_deref_rax64(b);
      else if (ty_is8(node->ty)) emit_load_byte_at_rax(b);
                                                                               
      else if (node->ty == TY_DOUBLE) { emit_mov_rdx_rax(b); emit_load_dbl_at_rdx(b); }
      else emit_deref_eax(b);                           
}

                                            
                                                                     
                                     
//@fn 1 e2dc8c2afacc51ed8fbf8e65fd43f3ca12eeab7d42a55334936c0a56f3615589 #01329
static void gen_assign(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
                                                                             
                                                      
                                                             
                                                      
      if (node->lhs->kind == ND_VAR && node->lhs->is_global
          && (ty_is32(node->lhs->ty) || ty_is8(node->lhs->ty)) && is_addr_value(node->rhs))
        error_at_node(node, "地址值（64 位）不能装进全局 int / char / uint_8 / uint_32 变量——"
                            "全局变量会被按 4/1 字节写回，"
                            "高 32 位必然丢失（不静默截断）。请把地址存在**局部** int * 变量里，"
                            "或用局部变量接收后再逐值算出所需整数");
                                                         
      bool direct = is_direct_var(node->lhs);                             
      if (direct) {
        if (node->lhs->ty == TY_DOUBLE) {                                                 
          gen_expr(c, node->rhs);
          slot_store_dbl(b, node->lhs->offset);
          return;
        }
                                                             
                                                                      
        if (node->lhs->ty == TY_PTR || node->lhs->ty == TY_FUNCPTR)
          check_ptr_target(node, node->rhs);                  
        gen_expr(c, node->rhs);
        if (node->lhs->ty == TY_PTR || node->lhs->ty == TY_FUNCPTR)
          slot_store_rax64(b, node->lhs->offset);
                                                                  
                                                                
                                                                       
                                           
        else if (ty_is64(node->lhs->ty)) {
          if (!is64_value(node->rhs)) {
            if (ty_uns(node->lhs->ty) && ty_uns(expr_ty_of(node->rhs))) emit_u2l(b);
            else emit_movsxd_rax_eax(b);
          }
          slot_store_rax64(b, node->lhs->offset);
        }
        else if (ty_is8(node->lhs->ty)) { slot_store_byte(b, node->lhs->offset); emit_movzx_eax_al(b); }                                       
                                                                       
                                                                
        else slot_store_eax(b, node->lhs->offset);
        return;
      }
                                                               
                                                                     
                                                                  
                                                                    
                                                                              
                                                  
                                                                   
                                                                         
                                                                    
                                                                      
                                                                      
                                                                     
                                             
      if ((node->lhs->kind == ND_DEREF || (node->lhs->kind == ND_VAR && (node->lhs->is_ref || node->lhs->is_global)))
          && node->lhs->ty == TY_DOUBLE) {
        gen_expr(c, node->rhs);                                                 
        slot_store_dbl(b, c->scratch_off);              
        gen_lvalue_addr(c, node->lhs);                        
        emit_mov_rdx_rax(b);                                  
        slot_load_dbl(b, c->scratch_off);                
        emit_store_dbl_at_rdx(b);                                   
        return;
      }
                                       
      if ((ty_is32(node->lhs->ty) || ty_is8(node->lhs->ty)) && is_addr_value(node->rhs))
        error_at_node(node, "地址值是 64 位，装不进 4 字节的 int/uint_32 / 1 字节的 char/uint_8 目标"
                            "（数组元素、结构体字段、解引用都只有这么宽）"
                            "——请把目标声明成 int *（或先存进一个 int * 变量再整体赋值）");
      if (node->lhs->kind == ND_DEREF && node->lhs->ty == TY_PTR) check_ptr_target(node, node->rhs);
      gen_expr(c, node->rhs);                                            
                                                              
                                            
                                             
      if (ty_is64(node->lhs->ty) && !is64_value(node->rhs)) {
        if (ty_uns(node->lhs->ty) && ty_uns(expr_ty_of(node->rhs))) emit_u2l(b);
        else emit_movsxd_rax_eax(b);
      }
      slot_store_rax64(b, c->scratch_off);                               
      gen_lvalue_addr(c, node->lhs);                                     
      emit_push_rax(b);
      emit_pop_rdx(b);                                     
      slot_load_rax64(b, c->scratch_off);               
                                                               
                                                            
                                                                            
                                                 
                                                            
                                                                     
                                                                      
                                                             
      bool wide = is_addr_expr(node->rhs) ||
                  (node->lhs->kind == ND_DEREF
                   && (node->lhs->ty == TY_PTR || node->lhs->ty == TY_FUNCPTR)) ||
                  ty_is64(node->lhs->ty);
      if (node->lhs->kind == ND_DEREF && ty_is8(node->lhs->ty)) {
        emit_store_byte_at_rdx(b);                                                 
        emit_movzx_eax_al(b);                                                          
      }
      else if (wide) emit_store_rax_at_rdx(b);              
      else emit_store_eax_at_edx(b);                                
      return;
}

                                                                
               
                                                                       
                                                  
                                                                               
                                                           
                                                       
                                                          
                                                      
//@fn 1 4c9c4e114d950371d9dbcb6162356242b003bed8e22481594174fff1d740918b #01330
static void emit_mov_rcx_mem_rdx(Buf *b, int off) {                                   
  const uint8_t x[] = {0x48, 0x8B, 0x8A};
  buf_bytes(b, x, 3);
  buf_u32(b, (uint32_t)off);
}
//@fn 1 ef0f59fc473f2eb8cd0e70624c022194d6a6b99920e42fdf945d3000de71012c #01331
static void emit_mov_mem_rax_rcx(Buf *b, int off) {                                    
  const uint8_t x[] = {0x48, 0x89, 0x88};
  buf_bytes(b, x, 3);
  buf_u32(b, (uint32_t)off);
}
//@fn 1 a6620f8d4d07bc4b44ba7ab417b63e058ab33e00cc8eb5d8c0f96242f991db89 #01332
static void emit_mov_cl_mem_rdx(Buf *b, int off) {                                   
  const uint8_t x[] = {0x8A, 0x8A};
  buf_bytes(b, x, 2);
  buf_u32(b, (uint32_t)off);
}
//@fn 1 15b6ea4a53dac3a8fbc7c79c7002ea890af46ea83000a79720cb966535a05dd9 #01333
static void emit_mov_mem_rax_cl(Buf *b, int off) {                          
  const uint8_t x[] = {0x88, 0x88};
  buf_bytes(b, x, 2);
  buf_u32(b, (uint32_t)off);
}

                                                                     
                                                                        
                                  
//@fn 1 c0d47b8e0ee38b6d74c9be4b2711d74979d8b8dae7f5ebab71e2a939f05677a1 #01334
static void emit_struct_bytes_rdx_to_rax(Buf *b, int size) {
  int off = 0;
  for (; off + 8 <= size; off += 8) {              
    emit_mov_rcx_mem_rdx(b, off);
    emit_mov_mem_rax_rcx(b, off);
  }
  for (; off < size; off++) {                              
    emit_mov_cl_mem_rdx(b, off);
    emit_mov_mem_rax_cl(b, off);
  }
}

                                                       
                                                     
//@fn 1 2ff18ede89982435ad84a5f2f37fca1552a46de82d1cb93cba3d8afd0fcc94e4 #01335
static void emit_struct_zero_at_rax(Buf *b, int size) {
  const uint8_t xor_ecx[] = {0x31, 0xC9};                
  buf_bytes(b, xor_ecx, 2);
  int off = 0;
  for (; off + 8 <= size; off += 8) emit_mov_mem_rax_rcx(b, off);
  for (; off < size; off++) emit_mov_mem_rax_cl(b, off);                        
}

                            
                                                     
                                         
//@fn 1 270a2659b253531db37f39fc269bcc0d772f778b391a9b5c2b79374c667bfbeb #01336
static void gen_struct_zero(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  int size = c->prog->structs[node->struct_idx].size;
  if (size <= 0) return;
  gen_lvalue_addr(c, node->lhs);                         
  emit_struct_zero_at_rax(b, size);
}

                                                 
                                                         
                             
//@fn 1 f3cb67e0ac61cfc88c1b95eb07a6c276644cac08e251a3cf508b3485c722caf6 #01337
static void gen_struct_copy(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  int size = c->prog->structs[node->struct_idx].size;
  if (size <= 0) return;
                                                            
                                                         
                                                  
                                         
  if (node->rhs && node->rhs->kind == ND_CALL && node->rhs->func_index >= 0
      && c->prog->funcs[node->rhs->func_index].ret_ty == TY_STRUCT) {
    gen_expr(c, node->rhs);
    return;
  }
  gen_lvalue_addr(c, node->lhs);                          
  slot_store_rax64(b, c->scratch_off);                          
  gen_expr(c, node->rhs);                                                     
  emit_mov_rdx_rax(b);                                
  slot_load_rax64(b, c->scratch_off);                 
  emit_struct_bytes_rdx_to_rax(b, size);
}

                                                   
                                                                        
//@fn 1 163b3315d4104690ffdbac64b33cc470d56074ec15ceda691b466dbdeefefeb6 #01338
static void gen_assign_op(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
      bool direct = is_direct_var(node->lhs);                             
      bool lvchar = lv_is_char(node->lhs);                                       
                                                              
                                                                         
                                                       
      if (expr_is_dbl(node->lhs)) {
        char op = node->kind == ND_ADD_ASSIGN ? '+' : node->kind == ND_SUB_ASSIGN ? '-'
                : node->kind == ND_MUL_ASSIGN ? '*' : '/';
        if (node->kind != ND_ADD_ASSIGN && node->kind != ND_SUB_ASSIGN
            && node->kind != ND_MUL_ASSIGN && node->kind != ND_DIV_ASSIGN)
          error("内部错误：double 复合赋值只支持 += -= *= /=（parse 应已拦下）");
        if (direct) {
          gen_expr(c, node->rhs);                                  
          emit_movapd_xmm1_xmm0(b);                                
          slot_load_dbl(b, node->lhs->offset);                                  
          emit_sse_binop(b, op);                                         
          slot_store_dbl(b, node->lhs->offset);
        } else {
          gen_lvalue_addr(c, node->lhs);                            
          emit_push_rax(b);                                                
          gen_expr(c, node->rhs);                                  
          emit_movapd_xmm1_xmm0(b);                                
          emit_pop_rdx(b);                                                      
          emit_load_dbl_at_rdx(b);                                 
          emit_sse_binop(b, op);
          emit_store_dbl_at_rdx(b);                                 
        }
        return;
      }
                                                                       
      bool ptr_direct = direct && node->lhs->ty == TY_PTR &&
                        (node->kind == ND_ADD_ASSIGN || node->kind == ND_SUB_ASSIGN);
      if (ptr_direct) {
        gen_expr(c, node->rhs);
                                                                             
                                                                          
        if (is_addr_expr(node->rhs)) emit_mov_rcx_rax(b);                       
        else emit_movsxd_rcx_eax(b);                                       
        slot_load_rax64(b, node->lhs->offset);                    
        if (node->kind == ND_ADD_ASSIGN) emit_add64(b);
        else emit_sub64(b);
        slot_store_rax64(b, node->lhs->offset);           
        return;
      }
      if (!direct) {
        gen_lvalue_addr(c, node->lhs);                
        emit_push_rax(b);
        gen_expr(c, node->rhs);
        emit_mov_ecx_eax(b);                                       
        emit_pop_rdx(b);                              
        if (lvchar) emit_load_byte_at_rdx(b);                              
        else emit_load_eax_at_edx(b);                    
        emit_push_rdx(b);                          
        switch (node->kind) {
          case ND_ADD_ASSIGN: emit_add(b); break;
          case ND_SUB_ASSIGN: emit_sub(b); break;
          case ND_MUL_ASSIGN: emit_imul(b); break;
          case ND_DIV_ASSIGN: emit_cdq(b); emit_idiv(b); break;
          case ND_MOD_ASSIGN: emit_cdq(b); emit_idiv(b); emit_mov_eax_edx(b); break;
          case ND_AND_ASSIGN: emit_and(b); break;
          case ND_OR_ASSIGN: emit_or(b); break;
          case ND_XOR_ASSIGN: emit_xor(b); break;
          case ND_SHL_ASSIGN: emit_shl(b); break;
          case ND_SHR_ASSIGN: emit_sar(b); break;
          default: break;
        }
        emit_pop_rdx(b);                        
        if (lvchar) { emit_store_byte_at_rdx(b); emit_movzx_eax_al(b); }                                              
                                                         
                                                                    
                                                                 
                                                                   
                                                                
        else if (node->lhs->is_global) {
          if (!is_addr_value(node->rhs)) emit_movsxd_rax_eax(b);                     
          slot_store_rax64(b, c->scratch_off);                                          
          gen_lvalue_addr(c, node->lhs);                                                   
          emit_mov_rdx_rax(b);
          slot_load_rax64(b, c->scratch_off);
          emit_store_rax_at_rdx(b);                                                
        }
        else emit_store_eax_at_edx(b);                      
        return;
      }
      gen_expr(c, node->rhs);
      emit_mov_ecx_eax(b);                         
                                                                    
                                                      
                                                                 
      if (lvchar) slot_load_byte(b, node->lhs->offset);                           
      else slot_load_eax(b, node->lhs->offset);              
      switch (node->kind) {
        case ND_ADD_ASSIGN: emit_add(b); break;
        case ND_SUB_ASSIGN: emit_sub(b); break;
        case ND_MUL_ASSIGN: emit_imul(b); break;
        case ND_DIV_ASSIGN: emit_cdq(b); emit_idiv(b); break;
        case ND_MOD_ASSIGN: emit_cdq(b); emit_idiv(b); emit_mov_eax_edx(b); break;
        case ND_AND_ASSIGN: emit_and(b); break;
        case ND_OR_ASSIGN: emit_or(b); break;
        case ND_XOR_ASSIGN: emit_xor(b); break;
        case ND_SHL_ASSIGN: emit_shl(b); break;
        case ND_SHR_ASSIGN: emit_sar(b); break;
        default: break;
      }
      if (lvchar) { slot_store_byte(b, node->lhs->offset); emit_movzx_eax_al(b); }                                              
      else slot_store_eax(b, node->lhs->offset);                         
      return;
}

                                                                                   
                                                                  
                                     
//@fn 1 9daa569272b7432dc34193d7a79b944e04286e760e65995bafa6fdb66cde1108 #01339
static void gen_incdec(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  switch (node->kind) {
    case ND_PRE_INC: {
      bool direct = is_direct_var(node->lhs);                             
                                                                
                                                                  
                                                        
      if (ty_is64(node->lhs->ty)) {
        if (direct) {
          slot_load_rax64(b, node->lhs->offset);
          emit_inc_rax(b);
          slot_store_rax64(b, node->lhs->offset);
          return;
        }
        gen_lvalue_addr(c, node->lhs);                
        emit_mov_rdx_rax(b);                        
        emit_load_rax_at_rdx(b);                          
        emit_inc_rax(b);                            
        emit_store_rax_at_rdx(b);                     
        return;                                             
      }
                                                                     
      if (direct && node->lhs->ty == TY_PTR) {
        slot_load_rax64(b, node->lhs->offset);
        emit_inc_rax(b);
        slot_store_rax64(b, node->lhs->offset);
        return;
      }
      bool lvchar = lv_is_char(node->lhs);                                   
      if (direct) {
        if (lvchar) slot_inc_byte(b, node->lhs->offset);
        else slot_inc_mem(b, node->lhs->offset);
        if (lvchar) slot_load_byte(b, node->lhs->offset);
        else slot_load_eax(b, node->lhs->offset);
        return;
      }
      gen_lvalue_addr(c, node->lhs);                
      emit_mov_rdx_rax(b);                        
                                                           
                                                            
      if (node->lhs->is_global && !lvchar) {
        emit_load_rax_at_rdx(b);                            
        emit_inc_rax(b);
        emit_store_rax_at_rdx(b);                         
        return;                                           
      }
      if (lvchar) emit_inc_byte_at_edx(b);              
      else emit_inc_mem_edx(b);                    
      if (lvchar) emit_load_byte_at_rdx(b);                    
      else emit_load_eax_at_edx(b);                    
      return;
    }
    case ND_PRE_DEC: {
      bool direct = is_direct_var(node->lhs);                             
                                                                        
      if (ty_is64(node->lhs->ty)) {
        if (direct) {
          slot_load_rax64(b, node->lhs->offset);
          emit_dec_rax(b);
          slot_store_rax64(b, node->lhs->offset);
          return;
        }
        gen_lvalue_addr(c, node->lhs);
        emit_mov_rdx_rax(b);
        emit_load_rax_at_rdx(b);
        emit_dec_rax(b);
        emit_store_rax_at_rdx(b);
        return;
      }
                                      
      if (direct && node->lhs->ty == TY_PTR) {
        slot_load_rax64(b, node->lhs->offset);
        emit_dec_rax(b);
        slot_store_rax64(b, node->lhs->offset);
        return;
      }
      bool lvchar = lv_is_char(node->lhs);                             
      if (direct) {
        if (lvchar) slot_dec_byte(b, node->lhs->offset);
        else slot_dec_mem(b, node->lhs->offset);
        if (lvchar) slot_load_byte(b, node->lhs->offset);
        else slot_load_eax(b, node->lhs->offset);
        return;
      }
      gen_lvalue_addr(c, node->lhs);
      emit_mov_rdx_rax(b);
                                                  
      if (node->lhs->is_global && !lvchar) {
        emit_load_rax_at_rdx(b);
        emit_dec_rax(b);
        emit_store_rax_at_rdx(b);
        return;
      }
      if (lvchar) emit_dec_byte_at_edx(b);
      else emit_dec_mem_edx(b);
      if (lvchar) emit_load_byte_at_rdx(b);
      else emit_load_eax_at_edx(b);
      return;
    }
                                               
    case ND_POST_INC: {
      bool direct = is_direct_var(node->lhs);                             
                                                                     
                                                            
                                                                         
                                 
      if (ty_is64(node->lhs->ty)) {
        if (direct) {
          slot_load_rax64(b, node->lhs->offset);              
          emit_push_rax(b);
          slot_load_rax64(b, node->lhs->offset);
          emit_inc_rax(b);
          slot_store_rax64(b, node->lhs->offset);
          emit_pop_rax(b);                                          
          return;
        }
        gen_lvalue_addr(c, node->lhs);
        emit_mov_rdx_rax(b);                                  
        emit_load_rax_at_rdx(b);                              
        emit_push_rax(b);
        emit_inc_rax_at_rdx(b);                                    
        emit_pop_rax(b);                                            
        return;
      }
                                                  
      if (direct && node->lhs->ty == TY_PTR) {
        slot_load_rax64(b, node->lhs->offset);              
        emit_push_rax(b);
        slot_load_rax64(b, node->lhs->offset);
        emit_inc_rax(b);
        slot_store_rax64(b, node->lhs->offset);
        emit_pop_rax(b);                                           
        return;
      }
      bool lvchar = lv_is_char(node->lhs);
      if (direct) {
        if (lvchar) slot_load_byte(b, node->lhs->offset);                     
        else slot_load_eax(b, node->lhs->offset);
        if (lvchar) slot_inc_byte(b, node->lhs->offset);
        else slot_inc_mem(b, node->lhs->offset);
        return;
      }
      gen_lvalue_addr(c, node->lhs);
      emit_mov_rdx_rax(b);
                                            
                                                           
                                                
      if (node->lhs->is_global && !lvchar) {
        emit_load_rax_at_rdx(b);                                   
        slot_store_rax64(b, c->scratch_off);             
        emit_inc_rax_at_rdx(b);                                   
        gen_lvalue_addr(c, node->lhs);                              
        slot_load_rax64(b, c->scratch_off);                        
        return;
      }
      if (lvchar) emit_load_byte_at_rdx(b);                     
      else emit_load_eax_at_edx(b);              
      if (lvchar) emit_inc_byte_at_edx(b);
      else emit_inc_mem_edx(b);
      return;
    }
    case ND_POST_DEC: {
      bool direct = is_direct_var(node->lhs);                             
                                                                         
      if (ty_is64(node->lhs->ty)) {
        if (direct) {
          slot_load_rax64(b, node->lhs->offset);
          emit_push_rax(b);
          slot_load_rax64(b, node->lhs->offset);
          emit_dec_rax(b);
          slot_store_rax64(b, node->lhs->offset);
          emit_pop_rax(b);
          return;
        }
        gen_lvalue_addr(c, node->lhs);
        emit_mov_rdx_rax(b);
        emit_load_rax_at_rdx(b);
        emit_push_rax(b);
        emit_dec_rax_at_rdx(b);
        emit_pop_rax(b);
        return;
      }
                                       
      if (direct && node->lhs->ty == TY_PTR) {
        slot_load_rax64(b, node->lhs->offset);
        emit_push_rax(b);
        slot_load_rax64(b, node->lhs->offset);
        emit_dec_rax(b);
        slot_store_rax64(b, node->lhs->offset);
        emit_pop_rax(b);
        return;
      }
      bool lvchar = lv_is_char(node->lhs);
      if (direct) {
        if (lvchar) slot_load_byte(b, node->lhs->offset);
        else slot_load_eax(b, node->lhs->offset);
        if (lvchar) slot_dec_byte(b, node->lhs->offset);
        else slot_dec_mem(b, node->lhs->offset);
        return;
      }
      gen_lvalue_addr(c, node->lhs);
      emit_mov_rdx_rax(b);
                                                                 
      if (node->lhs->is_global && !lvchar) {
        emit_load_rax_at_rdx(b);
        slot_store_rax64(b, c->scratch_off);
        emit_dec_rax_at_rdx(b);                                   
        gen_lvalue_addr(c, node->lhs);
        slot_load_rax64(b, c->scratch_off);
        return;
      }
      if (lvchar) emit_load_byte_at_rdx(b);
      else emit_load_eax_at_edx(b);
      if (lvchar) emit_dec_byte_at_edx(b);
      else emit_dec_mem_edx(b);
      return;
    }
    default: break;
  }
}

                                                                 
                                                           
                                     
//@fn 1 daee7b12da8fa2ef3ca6a8f0a42cbc94dd4fe16351c92ed0fba2621e031e41ba #01340
static void gen_heap_op(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  switch (node->kind) {
    case ND_SHARED_ACQUIRE: {
                                                           
      Buf *b = &c->code;
      gen_expr(c, node->rhs);                                          
      emit_push_rax(b);                           
      emit_sub_rax8(b);                                     
      emit_mov_rdx_rax(b);                              
      emit_load_eax_at_edx(b);                              
      emit_inc_eax(b);                          
      emit_store_eax_at_edx(b);                           
      emit_pop_rax(b);                            
      slot_store_rax64(b, node->lhs->offset);                 
      return;
    }
    case ND_NEW: {                                                           
                                                           
      Node a[4];
      memset(a, 0, sizeof(a));
      a[0].kind = ND_NUM; a[0].val = 0;                                 
      a[1].kind = ND_NUM; a[1].val = 16;                           
      a[2].kind = ND_NUM; a[2].val = 0x3000;                                    
      a[3].kind = ND_NUM; a[3].val = 4;                               
      for (int i = 0; i < 3; i++) a[i].next = &a[i + 1];
      Node fake;
      memset(&fake, 0, sizeof(fake));
      fake.kind = ND_APICALL;
      fake.api_index = node->api_index;                                   
      fake.nargs = 4;
      fake.rhs = &a[0];
      gen_apicall(c, &fake);                                     
                                    
      int ok = new_label(c), end = new_label(c);
      emit_test64(b);
      emit_jcc_label(c, 0x85, ok);                            
      emit_mov_eax_imm(b, 0);
      emit_jmp_label(c, end);
      emit_label(c, ok);
                                                           
      emit_mov_rdx_rax(b);                                        
      emit_mov_eax_imm(b, 1);
      emit_store_eax_at_edx(b);                                   
                                                 
      emit_lea_rax_rdx8(b);                                         
      emit_label(c, end);
      return;
    }
    default: break;
  }
}

//@fn 1 03f4b20f7edd30547f16f8dbf81f469eef13e70541adb1b0f8637247ed944387 #01341
static void gen_expr(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  switch (node->kind) {
    case ND_NUM: emit_mov_eax_imm(b, node->val); return;
                                
    case ND_NUM64:                                                  
      emit_mov_rax_imm64(b, node->lval);
      return;
    case ND_I2L:                                         
      gen_expr(c, node->lhs);
      emit_movsxd_rax_eax(b);
      return;
    case ND_U2L:                                                     
      gen_expr(c, node->lhs);
      emit_u2l(b);
      return;
    case ND_L2I:                                          
      gen_expr(c, node->lhs);
      emit_l2i(b);
      return;
                                
    case ND_DBL: {
                                                    
                                                            
                                                   
      size_t r = note_dblref(c, node->dval);
      const uint8_t movsd[] = {0xF2, 0x0F, 0x10, 0x05};                             
      buf_bytes(b, movsd, 4);
      note_dbluse(c, r, c->code.len);
      buf_u32(b, 0);                                            
      return;
    }
    case ND_I2D:                                     
      gen_expr(c, node->lhs);
      emit_cvtsi2sd_xmm0_eax(b);
      return;
    case ND_D2I:                                                               
      gen_expr(c, node->lhs);
      emit_cvttsd2si_eax_xmm0(b);
      return;
                                                                
                                                  
                                                      
    case ND_CAST:
      gen_cast(c, node);
      return;
    case ND_STR: gen_str_literal(c, node); return;
    case ND_VAR: gen_var_read(c, node); return;
    case ND_DEREF: gen_deref(c, node); return;
    case ND_ASSIGN: gen_assign(c, node); return;
                                                         
    case ND_STRUCT_ZERO: gen_struct_zero(c, node); return;
    case ND_STRUCT_COPY: gen_struct_copy(c, node); return;
    case ND_FUNC_ADDR: {                                                      
      const uint8_t lea[] = {0x48, 0x8D, 0x05};
      buf_bytes(b, lea, 3);
      note_funcaddr(c, node->func_index);
      buf_u32(b, 0);                                     
      return;
    }
    case ND_ADDR: gen_lvalue_addr(c, node->lhs); return;
    case ND_REF_BIND:
                                         
      gen_lvalue_addr(c, node->rhs);
      slot_store_rax64(b, node->lhs->offset);
      return;
    case ND_ADD_ASSIGN: case ND_SUB_ASSIGN: case ND_MUL_ASSIGN:
    case ND_DIV_ASSIGN: case ND_MOD_ASSIGN:
    case ND_AND_ASSIGN: case ND_OR_ASSIGN: case ND_XOR_ASSIGN:
    case ND_SHL_ASSIGN: case ND_SHR_ASSIGN: gen_assign_op(c, node); return;
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV: case ND_MOD:
    case ND_BITAND: case ND_BITOR: case ND_BITXOR: case ND_SHL: case ND_SHR:
                                                               
      if (expr_is_dbl(node->lhs) || expr_is_dbl(node->rhs)) {
        gen_dbl_binop(c, node, node->kind == ND_ADD ? '+' : node->kind == ND_SUB ? '-'
                          : node->kind == ND_MUL ? '*' : '/');
        return;
      }
                                                                   
                                                                        
                                                        
                                                     
      gen_binop(c, node); return;
    case ND_POW: gen_pow(c, node); return;                       
    case ND_NEG:
                                                            
      if (expr_is_dbl(node->lhs)) { gen_dbl_neg(c, node); return; }
      gen_expr(c, node->lhs);
                                                                 
      if (expr_is_i64(node->lhs)) emit_neg64(b); else emit_neg(b);
      return;
                                                    
    case ND_TERN: {
      int else_l = new_label(c), end = new_label(c);
      if (!try_gen_cmp_branch(c, node->lhs, true, else_l)) {                                 
        gen_expr(c, node->lhs);
        if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
        emit_jcc_label(c, 0x84, else_l);             
      }
      gen_expr(c, node->rhs);                                      
      emit_jmp_label(c, end);
      emit_label(c, else_l);
      gen_expr(c, node->els);                  
      emit_label(c, end);
      return;
    }
    case ND_CALL: gen_call(c, node); return;
    case ND_APICALL:
      gen_apicall(c, node);          
                                                                                  
      return;
    case ND_SHARED_ACQUIRE: case ND_NEW: gen_heap_op(c, node); return;
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC: gen_incdec(c, node); return;
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE: case ND_GT: case ND_GE:
                                                                      
      if (expr_is_dbl(node->lhs) || expr_is_dbl(node->rhs)) { gen_dbl_cmp(c, node); return; }
      gen_cmp(c, node); return;
    case ND_LOGAND: gen_logand(c, node); return;
    case ND_LOGOR: gen_logor(c, node); return;
    case ND_NOT:
      gen_expr(c, node->lhs);
      if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
      emit_setcc(b, 0x94);                   
      emit_movzx_eax_al(b);
      return;
    case ND_BITNOT:                                                           
      gen_expr(c, node->lhs);
      if (expr_is_i64(node->lhs)) emit_not64(b); else emit_not(b);
      return;
    default:
      fprintf(stderr, "hlc: 内部错误：表达式出现语句节点（kind=%d）\n", (int)node->kind);
      exit(1);
  }
}

                                                   
                             
                                                    
                                                                      
                                                       
                                 
                                                      
                                                 
                                                                                
//@fn 1 184ab6fc0e718f19ecf549cd265f17a32523d3ffdc3d87dd15e41e5fdf1b4587 #01342
static bool dbg_is_container(NodeKind k) {
  return k == ND_BLOCK || k == ND_IF || k == ND_WHILE || k == ND_FOR || k == ND_SWITCH;
}

                                                                    
                                                      
//@fn 1 9c5f635953dc6b2be9f87ecbabc9bde66f77ce26cafe15434aeba202f9784e5d #01343
static void dbg_record(FuncCtx *c, Node *node, size_t start, size_t end) {
  if (!flint_debug_info || end <= start) return;
  if (c->ndbg == c->dbg_cap) {
    size_t cap = c->dbg_cap ? c->dbg_cap * 2 : 64;
    DebugRow *p = realloc(c->dbg, cap * sizeof(DebugRow));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    c->dbg = p;
    c->dbg_cap = cap;
  }
  c->dbg[c->ndbg].file = node->file;
  c->dbg[c->ndbg].line = node->line > 0 ? node->line : 1;
  c->dbg[c->ndbg].off = start;
  c->dbg[c->ndbg].len = end - start;
  c->ndbg++;
}

static void gen_stmt_inner(FuncCtx *c, Node *node);

//@fn 1 92693a15732f78a7e1a93413e777e31a431d0e5c400cfe439e7907565ca04130 #01344
static void gen_stmt(FuncCtx *c, Node *node) {
  if (!flint_debug_info || dbg_is_container(node->kind)) { gen_stmt_inner(c, node); return; }
  size_t start = c->code.len;
  gen_stmt_inner(c, node);
  dbg_record(c, node, start, c->code.len);
}

//@fn 1 cd91046b192793912fccbb466634d3bb5909bddd380ea92d7b8107c5443b80f6 #01345
static void gen_stmt_inner(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  switch (node->kind) {
    case ND_EXPR_STMT:
                                                          
                                                     
      if (node->lhs && try_fused_self_stmt(c, node->lhs)) return;
      if (node->lhs) gen_expr(c, node->lhs);
      return;
    case ND_BLOCK:
      for (Node *s = node->rhs; s; s = s->next) gen_stmt(c, s);
      return;
    case ND_RETURN:
                                        
                                                       
                                                           
                                                                              
                                                       
                                                                       
      if (c->ret_struct >= 0) {
        gen_expr(c, node->lhs);                                                  
        if (!(node->lhs && node->lhs->kind == ND_CALL
              && node->lhs->func_index >= 0
              && c->prog->funcs[node->lhs->func_index].ret_ty == TY_STRUCT)) {
          int size = c->prog->structs[c->ret_struct].size;
          emit_mov_rdx_rax(b);                                   
          slot_load_rax64(b, c->retbuf_off);                         
          emit_struct_bytes_rdx_to_rax(b, size);
        }
        emit_jmp_label(c, c->exit_label_id);
        return;
      }
      if (node->lhs) {
                                                                      
                                                             
                                                             
        if (flint_strict && !c->is_main && c->ret_ty == TY_INT && node->lhs->kind != ND_NUM
            && is_addr_value(node->lhs))
          error_at_node(node, "[E-STRICT-WIDTH] 地址值（64 位）从 int 返回函数里返回 ⇒ 高 32 位会被丢掉"
                              "（SPEC 记的 T1 遗留边界）。请把返回类型声明成 int *（-strict 诊断）");
        gen_expr(c, node->lhs);                           
                                                                             
                                                           
        if (!c->ret_dbl && expr_is_dbl(node->lhs)) emit_cvttsd2si_eax_xmm0(b);
      }
      if (c->ret_char) emit_movzx_eax_al(b);                                                    
      if (c->is_main) emit_mov_ecx_eax(b);                                 
      emit_jmp_label(c, c->exit_label_id);                 
      return;
    case ND_IF: {
      int else_l = new_label(c), end = new_label(c);
      size_t cstart = c->code.len;                                  
      if (!try_gen_cmp_branch(c, node->lhs, true, else_l)) {                                 
        gen_expr(c, node->lhs);              
        if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
        emit_jcc_label(c, 0x84, else_l);           
      }
      dbg_record(c, node->lhs, cstart, c->code.len);                          
      gen_stmt(c, node->rhs);              
      emit_jmp_label(c, end);
      emit_label(c, else_l);
      if (node->els) gen_stmt(c, node->els);
      emit_label(c, end);
      return;
    }
    case ND_WHILE: {
      int loop = new_label(c), end = new_label(c);
                                                        
                                                                 
                                                             
                                                               
      if (rev_cond_ok(c, node->lhs)) {
        int cond = new_label(c);
        loop_push(c, end, cond);                                    
        emit_jmp_label(c, cond);
        emit_label(c, loop);
        gen_stmt(c, node->rhs);              
        emit_label(c, cond);
        size_t cstart = c->code.len;
        if (!try_gen_cmp_branch(c, node->lhs, false, loop)) {                    
          gen_expr(c, node->lhs);
          if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
          emit_jcc_label(c, 0x85, loop);              
        }
        dbg_record(c, node->lhs, cstart, c->code.len);
        emit_label(c, end);
        loop_pop(c);
        return;
      }
                                                    
      loop_push(c, end, loop);
      emit_label(c, loop);
      size_t cstart = c->code.len;                     
      if (!try_gen_cmp_branch(c, node->lhs, true, end)) {                                  
        gen_expr(c, node->lhs);              
        if (is64_value(node->lhs)) emit_test64(b); else emit_test(b);
        emit_jcc_label(c, 0x84, end);          
      }
      dbg_record(c, node->lhs, cstart, c->code.len);                          
      gen_stmt(c, node->rhs);              
      emit_jmp_label(c, loop);
      emit_label(c, end);
      loop_pop(c);
      return;
    }
    case ND_FOR: {
      int loop = new_label(c), end = new_label(c);
                                                
                                                                      
                                                                  
      if (node->cond && rev_cond_ok(c, node->cond)) {
        int cond = new_label(c), cont = new_label(c);
        loop_push(c, end, cont);
        if (node->init) gen_stmt(c, node->init);
        emit_jmp_label(c, cond);
        emit_label(c, loop);
        gen_stmt(c, node->rhs);              
        emit_label(c, cont);                                            
        if (node->inc) gen_stmt(c, node->inc);
        emit_label(c, cond);
        if (node->cond) {
          size_t cstart = c->code.len;
          if (!try_gen_cmp_branch(c, node->cond, false, loop)) {                    
            gen_expr(c, node->cond);
            if (is64_value(node->cond)) emit_test64(b); else emit_test(b);
            emit_jcc_label(c, 0x85, loop);
          }
          dbg_record(c, node->cond, cstart, c->code.len);
        }
        emit_label(c, end);
        loop_pop(c);
        return;
      }
      int cont = new_label(c);                                                
      loop_push(c, end, cont);
      if (node->init) gen_stmt(c, node->init);
      emit_label(c, loop);
      if (node->cond) {
        size_t cstart = c->code.len;                     
        if (!try_gen_cmp_branch(c, node->cond, true, end)) {                               
          gen_expr(c, node->cond);
          if (is64_value(node->cond)) emit_test64(b); else emit_test(b);
          emit_jcc_label(c, 0x84, end);
        }
        dbg_record(c, node->cond, cstart, c->code.len);                          
      }
      gen_stmt(c, node->rhs);              
      emit_label(c, cont);                                            
      if (node->inc) gen_stmt(c, node->inc);
      emit_jmp_label(c, loop);
      emit_label(c, end);
      loop_pop(c);
      return;
    }
                                                     
                                                                                 
                                                
                                                                      
                                                                       
    case ND_SWITCH: {
      int end = new_label(c);
      loop_push_switch(c, end);
      size_t cstart = c->code.len;                                          
      gen_expr(c, node->lhs);                                
      dbg_record(c, node->lhs, cstart, c->code.len);                        
      int dflt = -1;
      for (Node *cs = node->rhs; cs; cs = cs->next) {
        if (cs->kind != ND_CASE) continue;
        cs->label_id = new_label(c);                                      
        if (cs->is_default) { dflt = cs->label_id; continue; }
        emit_cmp_eax_imm(b, cs->val);
        emit_jcc_label(c, 0x84, cs->label_id);           
      }
      emit_jmp_label(c, dflt >= 0 ? dflt : end);
      for (Node *s = node->rhs; s; s = s->next) {
        if (s->kind == ND_CASE) { emit_label(c, s->label_id); continue; }
        gen_stmt(c, s);
      }
      emit_label(c, end);
      loop_pop(c);
      return;
    }
                                              
    case ND_BREAK:
      emit_jmp_label(c, c->loops[c->nloops - 1].brk);
      return;
                                                                      
                                                            
    case ND_CONTINUE: {
      int i = c->nloops - 1;
      while (i >= 0 && c->loops[i].is_switch) i--;
      if (i < 0) {
        fprintf(stderr, "hlc: 内部错误：continue 不在循环上下文（parser 应已拦截）\n");
        exit(1);
      }
      emit_jmp_label(c, c->loops[i].cont);
      return;
    }
    default:
      fprintf(stderr, "hlc: 内部错误：语句出现表达式节点\n");
      exit(1);
  }
}

                               
                                                       
                                                  
//@fn 1 5b500969cb271721590082db7ce1e01746445922ce8608c595023b2a3ae1f874 #01346
static void collect_managed_vars(Node *n, int *uniq, int *nuniq, int *sh, int *nsh, int cap) {
  if (!n) return;
  switch (n->kind) {
    case ND_EXPR_STMT: {
      Node *e = n->lhs;
      if (!e) return;
                                                                                      
      Node *lv = NULL;
      if (e->kind == ND_ASSIGN && e->lhs && e->lhs->kind == ND_VAR) lv = e->lhs;
      else if (e->kind == ND_SHARED_ACQUIRE && e->lhs && e->lhs->kind == ND_VAR) lv = e->lhs;
      if (lv && (lv->is_own || lv->is_share)) {
        if (lv->is_own) { if (*nuniq < cap) uniq[(*nuniq)++] = lv->offset; }
        else { if (*nsh < cap) sh[(*nsh)++] = lv->offset; }
      }
      return;
    }
    case ND_BLOCK:
      for (Node *s = n->rhs; s; s = s->next) collect_managed_vars(s, uniq, nuniq, sh, nsh, cap);
      return;
    case ND_IF:
      collect_managed_vars(n->rhs, uniq, nuniq, sh, nsh, cap);
      collect_managed_vars(n->els, uniq, nuniq, sh, nsh, cap);
      return;
    case ND_WHILE:
      collect_managed_vars(n->rhs, uniq, nuniq, sh, nsh, cap);
      return;
    case ND_FOR:
      collect_managed_vars(n->init, uniq, nuniq, sh, nsh, cap);             
      collect_managed_vars(n->rhs, uniq, nuniq, sh, nsh, cap);
      return;
                                                           
                                                       
    case ND_SWITCH:
      for (Node *s = n->rhs; s; s = s->next) collect_managed_vars(s, uniq, nuniq, sh, nsh, cap);
      return;
    case ND_TERN:
      collect_managed_vars(n->rhs, uniq, nuniq, sh, nsh, cap);
      collect_managed_vars(n->els, uniq, nuniq, sh, nsh, cap);
      return;
    default: return;
  }
}

//@fn 1 2a8e93dd9bd1eb9378a1cb2cd1bdb5ebd1d378c69fdaa37eec6816ab10cee906 #01347
static void codegen_func(FuncCtx *c, FuncDef *fn, Program *prog) {
  g_rspm = 8;                                                    
                                                                         
                                             
  slotmap_begin_function(&c->code);
                                                                          
                                                                   
  int frame = fn->frame_bytes;
  if (frame < 32) frame = 32;
  frame = (frame + 15) / 16 * 16;                                                     
                                                         
                                                  
                                                                 
                                                              
                                                  
  c->scratch_off = frame + 8;
  frame = (frame + 8 + 15) / 16 * 16;

                                                        
                                                                             
                                                                            
  fn->frame_size = frame;

  emit_push_rbp(&c->code);
                                                                              
                                                  
                                    
  fn->ret_addr_off = 1 * FRAME_SLOT_BYTES;
  emit_mov_rbp_rsp(&c->code);
  emit_stack_alloc(&c->code, frame);                                 

                                         
                                            
                                                                 
                                            
                                                           
                                                        
                                                  
  int hid = (fn->ret_ty == TY_STRUCT) ? 1 : 0;
  if (hid) {
    slotmap_declare(fn->retbuf_off, TY_PTR, SF_PARAM);                       
    slot_store_rcx64(&c->code, fn->retbuf_off);
  }
  if (!fn->is_main) {
    for (int i = 0; i < fn->nargs; i++) {
                                                         
      slotmap_declare(fn->param_offsets[i], fn->param_ty[i],
                      SF_PARAM | (fn->param_ref[i] ? SF_REF : 0));
                                                                 
                                            
                                                                          
                                                        
      int pos = i + hid;
      if (pos >= 4) {
        int disp = 48 + (pos - 4) * 8;
        bool wide2 = fn->param_ref[i] || fn->param_ty[i] == TY_PTR || fn->param_ty[i] == TY_FUNCPTR
                  || ty_is64(fn->param_ty[i]);
        if (fn->param_ty[i] == TY_DOUBLE) {
          emit_load_rbp_pos(&c->code, disp, 2);                                      
          slot_store_dbl_xmm(&c->code, fn->param_offsets[i], 0);
        } else if (wide2) {
          emit_load_rbp_pos(&c->code, disp, 1);                                   
          slot_store_rax64(&c->code, fn->param_offsets[i]);
        } else {
          emit_load_rbp_pos(&c->code, disp, 0);                                   
          slot_store_eax(&c->code, fn->param_offsets[i]);
        }
        continue;
      }
      if (fn->param_ty[i] == TY_DOUBLE) {
        slot_store_dbl_xmm(&c->code, fn->param_offsets[i], pos);
        continue;
      }
                                                                    
      bool wide = fn->param_ref[i] || fn->param_ty[i] == TY_PTR || fn->param_ty[i] == TY_FUNCPTR
               || ty_is64(fn->param_ty[i]);
      switch (pos) {
        case 0:
          if (wide) slot_store_rcx64(&c->code, fn->param_offsets[i]);
          else slot_store_ecx(&c->code, fn->param_offsets[i]);
          break;
        case 1:
          if (wide) slot_store_rdx64(&c->code, fn->param_offsets[i]);
          else slot_store_edx(&c->code, fn->param_offsets[i]);
          break;
        case 2:
          if (wide) slot_store_r8_64(&c->code, fn->param_offsets[i]);
          else slot_store_r8d(&c->code, fn->param_offsets[i]);
          break;
        case 3:
          if (wide) slot_store_r9_64(&c->code, fn->param_offsets[i]);
          else slot_store_r9d(&c->code, fn->param_offsets[i]);
          break;
      }
    }
  }

                                          
                                                   
  int *uoffs = NULL, *soffs = NULL;
  int nown = 0, nshare = 0;
  if (fn->var_count > 0) {
    uoffs = xmalloc((size_t)fn->var_count * sizeof(int));
    soffs = xmalloc((size_t)fn->var_count * sizeof(int));
    collect_managed_vars(fn->body, uoffs, &nown, soffs, &nshare, fn->var_count);
                                                          
    for (int i = 0; i < nown; i++)   slotmap_declare(uoffs[i], TY_PTR, SF_MANAGED);
    for (int i = 0; i < nshare; i++) slotmap_declare(soffs[i], TY_PTR, SF_MANAGED);
    for (int i = 0; i < nown; i++) {
      emit_mov_eax_imm(&c->code, 0);
      slot_store_rax64(&c->code, uoffs[i]);           
    }
    for (int i = 0; i < nshare; i++) {
      emit_mov_eax_imm(&c->code, 0);
      slot_store_rax64(&c->code, soffs[i]);           
    }
  }

                                                        
  c->exit_label_id = new_label(c);

                                                         
                                                        
  c->prog = prog;                                                
  c->ret_ty = fn->ret_ty;                                          
  c->ret_struct = (fn->ret_ty == TY_STRUCT) ? fn->ret_struct : -1;                                       
  c->retbuf_off = fn->retbuf_off;
                                                    
  for (int it = 0; it < 8; it++) if (!ai_pass(fn->body)) break;

                                     
                                                              
                                                             
  slotmap_declare(c->scratch_off, TY_INT, SF_SCRATCH);
  slotmap_declare_ast(fn->body);

                                                  
                                                                  
                                                                    
                                                                  
                                                                            
                                                               
                                                  
  int saved_regs[8];
  int nreg = slotmap_plan_regs((ast_has_call(fn->body) || nown + nshare > 0) ? 1 : 0);
  if (nreg > 0) nreg = slotmap_regs_allocated(saved_regs, 8);
  for (int i = 0; i < nreg; i++) emit_push_saved_reg(&c->code, saved_regs[i]);
  int reg_pad = (nreg % 2) ? 8 : 0;                                         
  if (reg_pad) emit_sub_rsp(&c->code, reg_pad);

                                                          
                                                     
  slotmap_promote_params();

                                                      
                                       
                                                                  
  fn->nsaved = nreg > 8 ? 8 : nreg;
  for (int i = 0; i < fn->nsaved; i++) fn->saved_regs[i] = saved_regs[i];
  fn->push_bytes = 8 * fn->nsaved;                                    
                                                                                     
                                    
  fn->prolog_len = c->code.len;

  flint_stats_func_begin(fn->name);                             
  size_t st_len0 = c->code.len;
                
  for (Node *s = fn->body; s; s = s->next) gen_stmt(c, s);
  flint_stats_func_end(c->code.len - st_len0);                    

                    
                                                    
                                                           
                                                                               
                                                                 
                                                           
                                                             
                                                               
                                                  
                                                        
  if (fn->ret_ty == TY_STRUCT) {
    slot_load_rax64(&c->code, fn->retbuf_off);
    emit_struct_zero_at_rax(&c->code, prog->structs[fn->ret_struct].size);
  }
  else if (!fn->ret_void && c->ret_dbl) {
    size_t zidx = note_dblref(c, 0.0);
    const uint8_t movsd0[] = {0xF2, 0x0F, 0x10, 0x05};                             
    buf_bytes(&c->code, movsd0, 4);
    note_dbluse(c, zidx, c->code.len);
    buf_u32(&c->code, 0);                                               
  }
  if (fn->ret_ty != TY_STRUCT && !fn->ret_void && !c->ret_dbl) {
    emit_mov_eax_imm(&c->code, 0);
    if (fn->is_main) emit_mov_ecx_eax(&c->code);                       
  }

            
  emit_label(c, c->exit_label_id);

                                                            
                                                   
                                       
  if (nown + nshare > 0) {
    if (fn->is_main) emit_push_rcx(&c->code);
    else emit_push_rax(&c->code);
               
    for (int i = 0; i < nown; i++) {
      int skip = new_label(c);
      slot_load_rax64(&c->code, uoffs[i]);             
      emit_test64(&c->code);
      emit_jcc_label(c, 0x84, skip);                         
      emit_sub_rax8(&c->code);                                  
      emit_virtual_free(c, prog->api_free);                                      
      emit_label(c, skip);
    }
                             
    for (int i = 0; i < nshare; i++) {
      int skip = new_label(c);
      slot_load_rax64(&c->code, soffs[i]);             
      emit_test64(&c->code);
      emit_jcc_label(c, 0x84, skip);                         
      emit_sub_rax8(&c->code);                              
      emit_mov_rdx_rax(&c->code);                         
      emit_load_eax_at_edx(&c->code);                         
      emit_dec_eax(&c->code);                             
      emit_store_eax_at_edx(&c->code);                      
      emit_test(&c->code);                            
      emit_jcc_label(c, 0x85, skip);                                
      emit_mov_rax_rdx(&c->code);                         
      emit_virtual_free(c, prog->api_free);
      emit_label(c, skip);
    }
    if (fn->is_main) emit_pop_rcx(&c->code);
    else emit_pop_rax(&c->code);
  }

                               
                                                                     
                                 
                                                                      
                                                                     
  fn->epilog_off = c->code.len;
  slotmap_flush_all();
  if (reg_pad) emit_add_rsp(&c->code, reg_pad);
  for (int i = nreg - 1; i >= 0; i--) emit_pop_saved_reg(&c->code, saved_regs[i]);

  if (fn->is_main) {
    size_t disp_off = 0;
    emit_call_iat(&c->code, &disp_off);                         
    c->disp_off = disp_off;
  } else {
    emit_leave(&c->code);                        
    emit_ret(&c->code);                        
  }
  fn->epilog_len = c->code.len - fn->epilog_off;

  free(uoffs);
  free(soffs);

                                           

             
  resolve_patches(c);
}

                             
                                                        
                                          
//@fn 1 9afaa56fbb3abaec4c115618d7d1eb5144ef487c5996b2c98eb089007b79f506 #01348
GenResult codegen_main(Program prog) {
  int n = prog.nfuncs;
  int *order = xmalloc((size_t)n * sizeof(int));                         
  int *ctx_of_func = xmalloc((size_t)n * sizeof(int));                   
  size_t *offsets = xmalloc((size_t)n * sizeof(size_t));
  FuncCtx *ctxs = xcalloc((size_t)n, sizeof(FuncCtx));

                        
  int k = 0;
  order[k++] = prog.main_index;
  for (int i = 0; i < n; i++)
    if (i != prog.main_index) order[k++] = i;

  for (int i = 0; i < n; i++) {
    ctx_init(&ctxs[i]);
    ctxs[i].is_main = prog.funcs[order[i]].is_main;
                                                                            
    ctxs[i].ret_char = !prog.funcs[order[i]].ret_void
                    && prog.funcs[order[i]].ret_ty == TY_CHAR
                    && !prog.funcs[order[i]].is_main;
                                                                       
                                          
    ctxs[i].ret_dbl = !prog.funcs[order[i]].ret_void
                   && prog.funcs[order[i]].ret_ty == TY_DOUBLE
                   && !prog.funcs[order[i]].is_main;
    codegen_func(&ctxs[i], &prog.funcs[order[i]], &prog);
    ctx_of_func[order[i]] = i;
  }

                                          
  offsets[0] = 0;
  for (int i = 1; i < n; i++) offsets[i] = offsets[i - 1] + ctxs[i - 1].code.len;

                                                        
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t e = 0; e < c->nexts; e++) {
      int tctx = ctx_of_func[c->exts[e].target];
      size_t off = c->exts[e].off;
      uint32_t disp = (uint32_t)(offsets[tctx] - (offsets[i] + off + 4));
      buf_patch_u32(&c->code, off, disp);
    }
  }

                                                                     
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t a = 0; a < c->nfuncaddrs; a++) {
      int tctx = ctx_of_func[c->funcaddrs[a].target];
      size_t off = c->funcaddrs[a].off;
      uint32_t disp = (uint32_t)(offsets[tctx] - (offsets[i] + off + 4));
      buf_patch_u32(&c->code, off, disp);
    }
  }

                                                
                                                   
  size_t code_pure_len = offsets[n - 1] + ctxs[n - 1].code.len;                 
  size_t str_cursor = 0;
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t s = 0; s < c->nstrrefs; s++) {
      StrRef *r = &c->strrefs[s];
      r->str_off = str_cursor;
      str_cursor += (size_t)r->len + 1;            
      uint32_t disp = (uint32_t)((code_pure_len + r->str_off) - (offsets[i] + r->off + 4));
      buf_patch_u32(&c->code, r->off, disp);
    }
  }

                                                                              
                                                     
                                                             
                                                          
  GenResult r;
  r.globals = prog.globals;
  r.nglobals = prog.nglobals;
  r.data_size = prog.data_size;
  r.guses = NULL; r.nguses = 0; r.guses_cap = 0;                         
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t k = 0; k < c->nguses; k++) {
      if (r.nguses == r.guses_cap) {
        size_t cap = r.guses_cap ? r.guses_cap * 2 : 16;
        GUse *g = realloc(r.guses, cap * sizeof(GUse));
        if (!g) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
        r.guses = g;
        r.guses_cap = cap;
      }
      r.guses[r.nguses].off = offsets[i] + c->guses[k].off;             
      r.guses[r.nguses].gi = c->guses[k].gi;
      r.nguses++;
    }
  }

                                                                    
                                                   
                                      
  r.dbg_rows = NULL; r.ndbg_rows = 0; r.dbg_rows_cap = 0;
  r.dbg_funcs = NULL; r.ndbg_funcs = 0; r.dbg_funcs_cap = 0;
  if (flint_debug_info) {
    r.dbg_funcs_cap = (size_t)n;
    r.dbg_funcs = xmalloc((size_t)n * sizeof(DebugFuncSpan));
    for (int i = 0; i < n; i++) {
      FuncDef *fd = &prog.funcs[order[i]];
      DebugFuncSpan *sp = &r.dbg_funcs[i];
      sp->off = offsets[i];
      sp->len = ctxs[i].code.len;
      sp->name = fd->name;
                                                             
      sp->frame_size = fd->frame_size;
      sp->push_bytes = fd->push_bytes;
      sp->ret_addr_off = fd->ret_addr_off;
      sp->nsaved = fd->nsaved;
      for (int k = 0; k < fd->nsaved && k < 8; k++) sp->saved_regs[k] = fd->saved_regs[k];
      sp->prolog_len = fd->prolog_len;
      sp->epilog_off = fd->epilog_off;
      sp->epilog_len = fd->epilog_len;
                                            
      sp->vars = fd->dbg_vars;
      sp->nvars = fd->ndbg_vars;
      r.ndbg_funcs = i + 1;
    }
    for (int i = 0; i < n; i++) {
      FuncCtx *c = &ctxs[i];
      for (size_t k = 0; k < c->ndbg; k++) {
        if (r.ndbg_rows == r.dbg_rows_cap) {
          size_t cap = r.dbg_rows_cap ? r.dbg_rows_cap * 2 : 256;
          DebugRow *p = realloc(r.dbg_rows, cap * sizeof(DebugRow));
          if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
          r.dbg_rows = p;
          r.dbg_rows_cap = cap;
        }
        r.dbg_rows[r.ndbg_rows].file = c->dbg[k].file;
        r.dbg_rows[r.ndbg_rows].line = c->dbg[k].line;
        r.dbg_rows[r.ndbg_rows].off = offsets[i] + c->dbg[k].off;
        r.dbg_rows[r.ndbg_rows].len = c->dbg[k].len;
        r.ndbg_rows++;
      }
    }
  }

                                                          
  size_t dbl_base = (code_pure_len + str_cursor + 7) / 8 * 8;
  size_t dbl_pad = dbl_base - (code_pure_len + str_cursor);
  size_t dbl_cursor = 0;
  size_t ndbl_total = 0;
  for (int i = 0; i < n; i++) ndbl_total += ctxs[i].ndblrefs;
  unsigned long long *dbl_vals = ndbl_total ? (unsigned long long *)xcalloc(ndbl_total, sizeof(unsigned long long)) : NULL;
                                                    
  size_t dv = 0;
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t k = 0; k < c->ndblrefs; k++) {
      DblRef *r = &c->dblrefs[k];
      size_t tgt = dbl_base + dbl_cursor;
                                           
      for (size_t u = 0; u < r->noffs; u++)
        buf_patch_u32(&c->code, r->offs[u], (uint32_t)(tgt - (offsets[i] + r->offs[u] + 4)));
      dbl_vals[dv++] = r->bits;
      dbl_cursor += 8;
    }
  }

                                        
  Buf out;
  buf_init(&out);
  for (int i = 0; i < n; i++)
    buf_bytes(&out, ctxs[i].code.data, ctxs[i].code.len);
                      
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t s = 0; s < c->nstrrefs; s++) {
      buf_bytes(&out, (const uint8_t *)c->strrefs[s].str, (size_t)c->strrefs[s].len);
      buf_byte(&out, 0);
    }
  }
                                          
  for (size_t i = 0; i < dbl_pad; i++) buf_byte(&out, 0);
  for (size_t i = 0; i < dv; i++)
    for (int bsel = 0; bsel < 8; bsel++) buf_byte(&out, (uint8_t)(dbl_vals[i] >> (8 * bsel)));

                                                               
  r.code = out;
  r.disp_off = ctxs[0].disp_off;                

                                                       
                                            

                                                                    
  r.apis = NULL; r.napis = 0;
  r.api_sites = NULL; r.napi_sites = 0; r.api_sites_cap = 0;
  if (prog.napis > 0) {
    r.apis = xcalloc((size_t)prog.napis, sizeof(ApiDef));
    for (int i = 0; i < prog.napis; i++) {
      ApiDef *dst = &r.apis[i];
      ApiDef *src = &prog.apis[i];
      dst->dll = xmalloc(strlen(src->dll) + 1);
      strcpy(dst->dll, src->dll);
      dst->name = xmalloc(strlen(src->name) + 1);
      strcpy(dst->name, src->name);
                                                                                  
      if (src->import_name) {
        dst->import_name = xmalloc(strlen(src->import_name) + 1);
        strcpy(dst->import_name, src->import_name);
      }
      dst->nargs = src->nargs;
      dst->ret_void = src->ret_void;
    }
    r.napis = prog.napis;
  }
  for (int i = 0; i < n; i++) {
    FuncCtx *c = &ctxs[i];
    for (size_t s = 0; s < c->napicalls; s++) {
      if (r.napi_sites == r.api_sites_cap) {
        size_t cap = r.api_sites_cap ? r.api_sites_cap * 2 : 8;
        r.api_sites = realloc(r.api_sites, cap * sizeof(ApiCallRef));
        if (!r.api_sites) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
        r.api_sites_cap = cap;
      }
      r.api_sites[r.napi_sites].off = offsets[i] + c->apicalls[s].off;        
      r.api_sites[r.napi_sites].api = c->apicalls[s].api;
      r.napi_sites++;
    }
  }

  for (int i = 0; i < n; i++) {
    free(ctxs[i].code.data);
    free(ctxs[i].patches);
    free(ctxs[i].label_pos);
    free(ctxs[i].label_set);
    free(ctxs[i].exts);
    free(ctxs[i].strrefs);
    free(ctxs[i].dblrefs);
    free(ctxs[i].guses);                    
    free(ctxs[i].apicalls);
    free(ctxs[i].funcaddrs);
  }
  free(ctxs);
  free(order);
  free(ctx_of_func);
  free(offsets);
  return r;
}
