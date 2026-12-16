                                                
                 
                                                         
                                  
           
                                         
                                                   
                                         
                                               
                                                     
                                                                    
  
                                                                         
                          
                                                                                        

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
static void st_ins(void)  { if (flint_stats) g_st_ins++; }
static void st_slot(int off, int wide) { if (!flint_stats) return; g_st_slot++; if (wide) g_st_wvar++; (void)off; }
static void st_call(void) { if (flint_stats) g_st_call++; }

                                                               
                                                      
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
void flint_stats_func_end(size_t npc_bytes) {
  if (!flint_stats || g_fn_stats_n == 0) return;
  FuncStat *f = &g_fn_stats[g_fn_stats_n - 1];
  f->ins = g_st_ins; f->slot = g_st_slot; f->wvar = g_st_wvar;
  f->call = g_st_call; f->bjmp = 0; f->bytes = (unsigned long)npc_bytes;
  slotmap_summary(&f->sl);                             
}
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

static void rsp_assert_ok(const char *where) {
  if (g_rspm != 0)
    error("内部 rsp 对齐违规（%s 前 rsp≡%d，应 ≡0）——压栈未配对或帧未 16 对齐，改 codegen", where, g_rspm);
}

                             
void buf_init(Buf *b) { b->data = NULL; b->len = 0; b->cap = 0; }

static void buf_grow(Buf *b, size_t need) {
  if (b->len + need <= b->cap) return;
  size_t cap = b->cap ? b->cap * 2 : 64;
  while (cap < b->len + need) cap *= 2;
  b->data = realloc(b->data, cap);
  if (!b->data) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  b->cap = cap;
}

void buf_byte(Buf *b, uint8_t x) { buf_grow(b, 1); b->data[b->len++] = x; }

void buf_bytes(Buf *b, const uint8_t *p, size_t n) {
  buf_grow(b, n);
  memcpy(b->data + b->len, p, n);
  b->len += n;
}

void buf_u32(Buf *b, uint32_t x) {
  buf_byte(b, x & 0xFF);
  buf_byte(b, (x >> 8) & 0xFF);
  buf_byte(b, (x >> 16) & 0xFF);
  buf_byte(b, (x >> 24) & 0xFF);
}

void buf_u64(Buf *b, uint64_t x) {
  for (int i = 0; i < 8; i++) buf_byte(b, (x >> (8 * i)) & 0xFF);
}

void buf_patch_u32(Buf *b, size_t off, uint32_t x) {
  if (off + 4 > b->len) { fprintf(stderr, "hlc: 内部错误：补丁越界\n"); exit(1); }
  b->data[off] = x & 0xFF;
  b->data[off + 1] = (x >> 8) & 0xFF;
  b->data[off + 2] = (x >> 16) & 0xFF;
  b->data[off + 3] = (x >> 24) & 0xFF;
}

static void *xmalloc(size_t n) {
  void *p = malloc(n);
  if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  return p;
}

static void *xcalloc(size_t n, size_t sz) {
  void *p = calloc(n, sz);
  if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
  return p;
}

                                                            
static unsigned long long dbl_bits(double v) {
  unsigned long long b;
  memcpy(&b, &v, sizeof(b));
  return b;
}

                                                             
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

                                                          
                                                     
static void loop_push_switch(FuncCtx *c, int end) {
  loop_push(c, end, -1);
  c->loops[c->nloops - 1].is_switch = true;
}

static void loop_pop(FuncCtx *c) {
  if (c->nloops > 0) c->nloops--;
}

                            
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

                                            
static void emit_label(FuncCtx *c, int id) {
                                                             
                                                    
  slotmap_bb_boundary(BB_LABEL);
  c->label_pos[id] = c->code.len;
  c->label_set[id] = true;
}

                       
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

                                                 
static void g_use(FuncCtx *c, int gi) {
  note_guse(c, gi);
  buf_u32(&c->code, 0);
}

                                                       
                                                                         
                                
static void emit_lea_g(FuncCtx *c, int gi) {                                 
  const uint8_t x[] = {0x48, 0x8D, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
                                                       
                                                                          
                                                                 
                                                                   
static void emit_load_g64(FuncCtx *c, int gi) {                                               
  const uint8_t x[] = {0x48, 0x8B, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
static void emit_load_gbyte(FuncCtx *c, int gi) {                                           
  const uint8_t x[] = {0x0F, 0xB6, 0x05};
  buf_bytes(&c->code, x, 3);
  g_use(c, gi);
}
                                                                 
static void emit_load_gdbl(FuncCtx *c, int gi) {                                
  const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x05};
  buf_bytes(&c->code, x, 4);
  g_use(c, gi);
}

                                                        
                                                        
static void emit_inc_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0xFF, 0x02}; buf_bytes(b, x, 3); }                   
static void emit_dec_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0xFF, 0x0A}; buf_bytes(b, x, 3); }                   
static void emit_load_rax_at_rdx(Buf *b) { const uint8_t x[] = {0x48, 0x8B, 0x02}; buf_bytes(b, x, 3); }                        

                                                           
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

                               
static void emit_mov_eax_imm(Buf *b, int imm) { buf_byte(b, 0xB8); buf_u32(b, (uint32_t)imm); }
                                                                 
static void emit_cmp_eax_imm(Buf *b, int imm) { buf_byte(b, 0x3D); buf_u32(b, (uint32_t)imm); }
static void emit_mov_ecx_eax(Buf *b)          { const uint8_t x[] = {0x89, 0xC1}; buf_bytes(b, x, 2); }
static void emit_push_rax(Buf *b)             { buf_byte(b, 0x50); g_rspm = (g_rspm - 8) & 15; }
static void emit_pop_rax(Buf *b)              { buf_byte(b, 0x58); g_rspm = (g_rspm + 8) & 15; }
static void emit_pop_rcx(Buf *b)              { buf_byte(b, 0x59); g_rspm = (g_rspm + 8) & 15; }
static void emit_pop_rdx(Buf *b)              { buf_byte(b, 0x5A); g_rspm = (g_rspm + 8) & 15; }
static void emit_pop_r8(Buf *b)               { const uint8_t x[] = {0x41, 0x58}; buf_bytes(b, x, 2); g_rspm = (g_rspm + 8) & 15; }
static void emit_pop_r9(Buf *b)               { const uint8_t x[] = {0x41, 0x59}; buf_bytes(b, x, 2); g_rspm = (g_rspm + 8) & 15; }
                                                                     
                                                        
                                                     
                                                     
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
static void emit_leave(Buf *b)                { buf_byte(b, 0xC9); g_rspm = 8; }                         
static void emit_ret(Buf *b)                  { buf_byte(b, 0xC3); }

                                   
                                                                               
                                    
static void emit_deref_eax(Buf *b)            { const uint8_t x[] = {0x8B, 0x00}; buf_bytes(b, x, 2); }                        
static void emit_deref_rax64(Buf *b)          { const uint8_t x[] = {0x48, 0x8B, 0x00}; buf_bytes(b, x, 3); }                               
static void emit_store_rax_at_rdx(Buf *b)     { const uint8_t x[] = {0x48, 0x89, 0x02}; buf_bytes(b, x, 3); }                                  
                                             
static void emit_store_eax_at_edx(Buf *b)     { const uint8_t x[] = {0x89, 0x02}; buf_bytes(b, x, 2); }
static void emit_load_eax_at_edx(Buf *b)      { const uint8_t x[] = {0x8B, 0x02}; buf_bytes(b, x, 2); }
                                                         
static void emit_mov_rdx_rax(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xC2}; buf_bytes(b, x, 3); }
                          
static void emit_push_rdx(Buf *b)             { buf_byte(b, 0x52); g_rspm = (g_rspm - 8) & 15; }
                                       
static void emit_inc_mem_edx(Buf *b)          { const uint8_t x[] = {0xFF, 0x02}; buf_bytes(b, x, 2); }
static void emit_dec_mem_edx(Buf *b)          { const uint8_t x[] = {0xFF, 0x0A}; buf_bytes(b, x, 2); }
static void emit_add(Buf *b)                  { const uint8_t x[] = {0x01, 0xC8}; buf_bytes(b, x, 2); }
static void emit_sub(Buf *b)                  { const uint8_t x[] = {0x29, 0xC8}; buf_bytes(b, x, 2); }
                                                                          
                                                       
                                                                
static void emit_add_ecx_eax(Buf *b)          { const uint8_t x[] = {0x01, 0xC1}; buf_bytes(b, x, 2); }               
static void emit_sub_ecx_eax(Buf *b)          { const uint8_t x[] = {0x29, 0xC1}; buf_bytes(b, x, 2); }               
static void emit_and_ecx_eax(Buf *b)          { const uint8_t x[] = {0x21, 0xC1}; buf_bytes(b, x, 2); }               
static void emit_or_ecx_eax(Buf *b)           { const uint8_t x[] = {0x09, 0xC1}; buf_bytes(b, x, 2); }               
static void emit_xor_ecx_eax(Buf *b)          { const uint8_t x[] = {0x31, 0xC1}; buf_bytes(b, x, 2); }               
static void emit_imul(Buf *b)                 { const uint8_t x[] = {0x0F, 0xAF, 0xC1}; buf_bytes(b, x, 3); }
static void emit_cdq(Buf *b)                  { buf_byte(b, 0x99); }
static void emit_idiv(Buf *b)                 { const uint8_t x[] = {0xF7, 0xF9}; buf_bytes(b, x, 2); }
static void emit_mov_eax_edx(Buf *b)          { const uint8_t x[] = {0x89, 0xD0}; buf_bytes(b, x, 2); }
static void emit_neg(Buf *b)                  { const uint8_t x[] = {0xF7, 0xD8}; buf_bytes(b, x, 2); }
                                        
static void emit_and(Buf *b)                  { const uint8_t x[] = {0x21, 0xC8}; buf_bytes(b, x, 2); }               
static void emit_or(Buf *b)                   { const uint8_t x[] = {0x09, 0xC8}; buf_bytes(b, x, 2); }               
static void emit_xor(Buf *b)                  { const uint8_t x[] = {0x31, 0xC8}; buf_bytes(b, x, 2); }               
static void emit_shl(Buf *b)                  { const uint8_t x[] = {0xD3, 0xE0}; buf_bytes(b, x, 2); }                      
static void emit_sar(Buf *b)                  { const uint8_t x[] = {0xD3, 0xF8}; buf_bytes(b, x, 2); }                       
                                   
static void emit_mov_edx_imm(Buf *b, int imm) { buf_byte(b, 0xBA); buf_u32(b, (uint32_t)imm); }                               
static void emit_imul_eax_eax(Buf *b)         { const uint8_t x[] = {0x0F, 0xAF, 0xC0}; buf_bytes(b, x, 3); }                            
static void emit_imul_edx_eax(Buf *b)         { const uint8_t x[] = {0x0F, 0xAF, 0xD0}; buf_bytes(b, x, 3); }                           
static void emit_test_ecx(Buf *b)             { const uint8_t x[] = {0x85, 0xC9}; buf_bytes(b, x, 2); }                      
static void emit_test_cl_1(Buf *b)            { const uint8_t x[] = {0xF6, 0xC1, 0x01}; buf_bytes(b, x, 3); }                      
static void emit_sar_ecx_1(Buf *b)            { const uint8_t x[] = {0xD1, 0xF9}; buf_bytes(b, x, 2); }                            
                                                                    
static void emit_not(Buf *b)                  { const uint8_t x[] = {0xF7, 0xD0}; buf_bytes(b, x, 2); }           

                              
static void emit_cmp(Buf *b)                  { const uint8_t x[] = {0x39, 0xC8}; buf_bytes(b, x, 2); }
                
static void emit_test(Buf *b)                 { const uint8_t x[] = {0x85, 0xC0}; buf_bytes(b, x, 2); }
                           
static void emit_setcc(Buf *b, uint8_t cc)    { buf_byte(b, 0x0F); buf_byte(b, cc); buf_byte(b, 0xC0); }
static void emit_movzx_eax_al(Buf *b)         { const uint8_t x[] = {0x0F, 0xB6, 0xC0}; buf_bytes(b, x, 3); }

                                                                 
                                                             
                                                                               
                                                     
                                                              
                             
                                                                
                                                                         
                                         
                                                                  
                                                                                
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

                                                                          
static void emit_imul_imm(Buf *b, bool wide, int imm) {
  if (wide) buf_byte(b, 0x48);
  buf_byte(b, 0x69);
  buf_byte(b, 0xC0);
  buf_u32(b, (uint32_t)imm);
}

                                                                     
                                            
                                                                            

                                               
                                              
                                                    
static void emit_mov_rcx_rax(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xC1}; buf_bytes(b, x, 3); }               
static void emit_mov_r8_rax(Buf *b)           { const uint8_t x[] = {0x49, 0x89, 0xC0}; buf_bytes(b, x, 3); }              
static void emit_mov_r9_rax(Buf *b)           { const uint8_t x[] = {0x49, 0x89, 0xC1}; buf_bytes(b, x, 3); }              
static void emit_movsxd_rcx_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xC8}; buf_bytes(b, x, 3); }                                              
static void emit_movsxd_rax_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xC0}; buf_bytes(b, x, 3); }                                            
                                                               
                                                                       
                                                                 
                                                                             
static void emit_movsxd_rdx_eax(Buf *b)       { const uint8_t x[] = {0x48, 0x63, 0xD0}; buf_bytes(b, x, 3); }                  
static void emit_movsxd_r8_eax(Buf *b)        { const uint8_t x[] = {0x4C, 0x63, 0xC0}; buf_bytes(b, x, 3); }                 
static void emit_movsxd_r9_eax(Buf *b)        { const uint8_t x[] = {0x4C, 0x63, 0xC8}; buf_bytes(b, x, 3); }                 
static void emit_add64(Buf *b)                { const uint8_t x[] = {0x48, 0x01, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_sub64(Buf *b)                { const uint8_t x[] = {0x48, 0x29, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_cmp64(Buf *b)                { const uint8_t x[] = {0x48, 0x39, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_test64(Buf *b)               { const uint8_t x[] = {0x48, 0x85, 0xC0}; buf_bytes(b, x, 3); }                

                                            
                                                
                                                  
                                                                    
                                                                            
                                                                       
                                                        
static void emit_imul64(Buf *b)               { const uint8_t x[] = {0x48, 0x0F, 0xAF, 0xC1}; buf_bytes(b, x, 4); }                
static void emit_and64(Buf *b)                { const uint8_t x[] = {0x48, 0x21, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_or64(Buf *b)                 { const uint8_t x[] = {0x48, 0x09, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_xor64(Buf *b)                { const uint8_t x[] = {0x48, 0x31, 0xC8}; buf_bytes(b, x, 3); }               
static void emit_shl64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xE0}; buf_bytes(b, x, 3); }              
static void emit_sar64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xF8}; buf_bytes(b, x, 3); }                       
static void emit_not64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xD0}; buf_bytes(b, x, 3); }           
static void emit_neg64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xD8}; buf_bytes(b, x, 3); }           
static void emit_cqo(Buf *b)                  { const uint8_t x[] = {0x48, 0x99}; buf_bytes(b, x, 2); }                             
static void emit_idiv64(Buf *b)               { const uint8_t x[] = {0x48, 0xF7, 0xF9}; buf_bytes(b, x, 3); }                           
static void emit_mov_rax_rdx64(Buf *b)        { const uint8_t x[] = {0x48, 0x89, 0xD0}; buf_bytes(b, x, 3); }                    
                                                                         
static void emit_l2i(Buf *b)                  { const uint8_t x[] = {0x89, 0xC0}; buf_bytes(b, x, 2); }
                                                     
                                                            
                                                                       
                                                         
static void emit_shr(Buf *b)                  { const uint8_t x[] = {0xD3, 0xE8}; buf_bytes(b, x, 2); }                    
static void emit_shr64(Buf *b)                { const uint8_t x[] = {0x48, 0xD3, 0xE8}; buf_bytes(b, x, 3); }              
static void emit_xor_edx_edx(Buf *b)          { const uint8_t x[] = {0x31, 0xD2}; buf_bytes(b, x, 2); }                     
static void emit_xor_rdx_rdx(Buf *b)          { const uint8_t x[] = {0x48, 0x31, 0xD2}; buf_bytes(b, x, 3); }               
static void emit_div(Buf *b)                  { const uint8_t x[] = {0xF7, 0xF1}; buf_bytes(b, x, 2); }                         
static void emit_div64(Buf *b)                { const uint8_t x[] = {0x48, 0xF7, 0xF1}; buf_bytes(b, x, 3); }                   
                                                                      
static void emit_u2l(Buf *b)                  { const uint8_t x[] = {0x89, 0xC0}; buf_bytes(b, x, 2); }
                                                                           
                                                                   
                                            
                                                             
                                                                               
                                           
                                                
                                            
                                                      
                  
                                      
                   
                                             
                                            
                                                            
                                                       
                                       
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

                            
static void emit_push_rcx(Buf *b)             { buf_byte(b, 0x51); g_rspm = (g_rspm - 8) & 15; }                        
static void emit_lea_rax_rdx8(Buf *b)         { const uint8_t x[] = {0x48, 0x8D, 0x42, 0x08}; buf_bytes(b, x, 4); }                               
static void emit_sub_rax8(Buf *b)             { const uint8_t x[] = {0x48, 0x83, 0xE8, 0x08}; buf_bytes(b, x, 4); }                       
static void emit_mov_rax_rdx(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xD0}; buf_bytes(b, x, 3); }               
static void emit_inc_eax(Buf *b)              { const uint8_t x[] = {0x83, 0xC0, 0x01}; buf_bytes(b, x, 3); }                         
static void emit_dec_eax(Buf *b)              { const uint8_t x[] = {0x83, 0xC0, 0xFF}; buf_bytes(b, x, 3); }                          
static void emit_inc_rax(Buf *b)              { const uint8_t x[] = {0x48, 0xFF, 0xC0}; buf_bytes(b, x, 3); }                                                          
static void emit_dec_rax(Buf *b)              { const uint8_t x[] = {0x48, 0xFF, 0xC8}; buf_bytes(b, x, 3); }                                        

static void emit_push_rbp(Buf *b)             { buf_byte(b, 0x55); g_rspm = (g_rspm - 8) & 15; }
                                                                    
                                                                   
#define FRAME_SLOT_BYTES 8
static void emit_mov_rbp_rsp(Buf *b)          { const uint8_t x[] = {0x48, 0x89, 0xE5}; buf_bytes(b, x, 3); }

static void emit_sub_rsp(Buf *b, int imm) {
  g_rspm = (g_rspm - imm) & 15;
  if (imm <= 127) {
    const uint8_t x[] = {0x48, 0x83, 0xEC, (uint8_t)imm};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x81); buf_byte(b, 0xEC); buf_u32(b, (uint32_t)imm);
  }
}

                                              
static void emit_add_rsp(Buf *b, int imm) {
  g_rspm = (g_rspm + imm) & 15;
  if (imm <= 127) {
    const uint8_t x[] = {0x48, 0x83, 0xC4, (uint8_t)imm};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x81); buf_byte(b, 0xC4); buf_u32(b, (uint32_t)imm);
  }
}

                                                      
                                                          
                                                   
                                                                   
                                                                 
                                        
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

                                                                           
                                                               
                                                            
                                                     
                                             
                                                                       
                                                      
                                                                            
                                                         
static void emit_load_byte_at_rax(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0x00}; buf_bytes(b, x, 3); }                         
static void emit_load_byte_at_rdx(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0x02}; buf_bytes(b, x, 3); }                         
static void emit_store_byte_at_rdx(Buf *b) { const uint8_t x[] = {0x88, 0x02}; buf_bytes(b, x, 2); }                      
                                                              
static void emit_inc_byte_at_edx(Buf *b) { const uint8_t x[] = {0xFE, 0x02}; buf_bytes(b, x, 2); }                  
static void emit_dec_byte_at_edx(Buf *b) { const uint8_t x[] = {0xFE, 0x0A}; buf_bytes(b, x, 2); }                  
                                                                             
                                                          
static bool lv_is_char(Node *lv) { return ty_is8(lv->ty); }
                                                
                                                                             
                                                                
                                                                              
                                                                      

                                       
static void emit_call_iat(Buf *b, size_t *disp_off) {
  rsp_assert_ok("ExitProcess 调用");              
  slotmap_note_call();                                           
  st_call(); st_ins();
  buf_byte(b, 0xFF);
  buf_byte(b, 0x15);
  *disp_off = b->len;
  buf_u32(b, 0);
}

                                   
static void emit_jmp_label(FuncCtx *c, int label) {
  slotmap_bb_boundary(BB_JMP);                                          
  buf_byte(&c->code, 0xE9);
  note_patch(c, label);
  buf_u32(&c->code, 0);
}

                                                                                        
static void emit_jcc_label(FuncCtx *c, uint8_t cc, int label) {
  slotmap_bb_boundary(BB_JCC);                                     
  buf_byte(&c->code, 0x0F);
  buf_byte(&c->code, cc);
  note_patch(c, label);
  buf_u32(&c->code, 0);
}

                                  
static void gen_expr(FuncCtx *c, Node *node);
static void gen_stmt(FuncCtx *c, Node *node);

                                       
                       
                                  
                                                   
                                                                       
                                                         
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

                                       
                                                                  
                                                     
                                  
                                                            
                                                        
                                                  
                                                  
static bool is64_value(Node *n) { return is_addr_expr(n) || expr_is_i64(n); }

                                                                  
                                                                     
                                                                        
                                                                
                                                                   
                                                                    
                                                              
                                                          
                                                               
                                           
                                                         
                                                        
static bool slot_marked(int off) {
  (void)off;
  return false;
}

                                                  
                                                                  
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

                                     
                                                                               
                                                                                     
                                                                        
                                                          
                                                               
                                                                         
                                                        
                                                              
static bool addr_diff_is_scalar(Node *n) {
  if (!n || n->kind != ND_SUB) return false;
  return is_addr_value(n->lhs) && is_addr_value(n->rhs);
}

                                                                
                                                                    
                                                                           
                                                                                          
                                                             
                                                                      
                                                                   
                                                                               
static void emit_arg_rax_to_gp(Buf *b, int gi, Node *arg) {
                                                            
  bool addr = is_addr_value(arg) || is_addr_expr(arg) || expr_is_i64(arg);
  if (gi == 0)      { if (addr) emit_mov_rcx_rax(b); else emit_movsxd_rcx_eax(b); }
  else if (gi == 1) { if (addr) emit_mov_rdx_rax(b); else emit_movsxd_rdx_eax(b); }
  else if (gi == 2) { if (addr) emit_mov_r8_rax(b);  else emit_movsxd_r8_eax(b); }
  else              { if (addr) emit_mov_r9_rax(b);  else emit_movsxd_r9_eax(b); }
}

                                                                         
                                                        
                                              
                                                      
                                                        
                                                                       
                                                                 
static void error_at_node(Node *n, const char *msg);                         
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

                                         
                                                                            
                                                                                          
                                                                                
                                     
                                                                        
                                                                       
                                                                              
                                                     
                                                               
                                                  
                                                                        
                                           
static bool is_local_array_var(Node *n) {
  return n && n->kind == ND_VAR && n->ty == TY_ARR && !n->is_ref && !n->is_global;
}
static bool is_local_ptr_var(Node *n) {
  return n && n->kind == ND_VAR && n->ty == TY_PTR && !n->is_ref && !n->is_global;
}

                                       
                                                               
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

                                                                              
static bool split_elem_addr(Node *addr, Node **base, Node **idx, int *scale) {
  if (!addr || addr->kind != ND_ADD || !addr->lhs || !addr->rhs) return false;
  Node *l = addr->lhs, *r = addr->rhs;
  if (r->kind == ND_MUL && r->rhs && r->rhs->kind == ND_NUM) { *base = l; *idx = r->lhs; *scale = r->rhs->val; return true; }
  if (l->kind == ND_MUL && l->rhs && l->rhs->kind == ND_NUM) { *base = r; *idx = l->lhs; *scale = l->rhs->val; return true; }
  if (r->kind == ND_NUM) { *base = l; *idx = r; *scale = 1; return true; }                  
  return false;
}

                                                  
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

                               
static bool elem_of(Node *n, ElemAddr *ea, Node **idx) {
  if (!n || n->kind != ND_DEREF || n->ty != TY_INT) return false;
  return n->lhs && make_elem_addr(n->lhs, ea, idx);
}

                                                                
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
static bool same_elem(Node *x, Node *y) {
  ElemAddr ex, ey; Node *ix = NULL, *iy = NULL;
  if (!elem_of(x, &ex, &ix) || !elem_of(y, &ey, &iy)) return false;
  if (ex.base_off != ey.base_off || ex.scale != ey.scale || ex.has_idx != ey.has_idx) return false;
  if (!ex.has_idx) return ex.cidx == ey.cidx;
  return same_int_expr(ix, iy);
}

                                                
                                          
                                                                           
                                                               
                      
                                               
                                                                        
                         
                                                           
static bool same_int_var(Node *a, Node *b) {
  return a && b && a->kind == ND_VAR && b->kind == ND_VAR
      && !a->is_ref && !b->is_ref && !a->is_global && !b->is_global
      && a->ty == TY_INT && b->ty == TY_INT && a->offset == b->offset;
}
static bool is_reg_int_var(Node *n) {
  return n && n->kind == ND_VAR && !n->is_ref && !n->is_global && n->ty == TY_INT
      && slotmap_kind_of(n->offset) == SLOTK_REG;
}

                                                                              
                                              
                                                
                                                          
                                                              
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

                                                             
static void error_at_node(Node *n, const char *msg) {
  if (n && n->loc) error_at(n->loc, "%s", (char *)msg);
  else error((char *)msg);
}

                                                                 
                                            
static void error_at_nodef(Node *n, const char *fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  error_at_node(n, buf);
}

                                                          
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

                                                               
                                                         
                                                                          
                                     
static int simple_int_var_off(Node *n) {
  if (!n || n->kind != ND_VAR) return -1;
  if (n->is_global || n->is_ref) return -1;
  if (n->ty != TY_INT) return -1;
  if (slot_marked(n->offset)) return -1;
  if (n->offset <= 0) return -1;
  return n->offset;
}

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

                                           
                                                        
                                                                           
static void emit_movq_rax_xmm0(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x7E, 0xC0}; buf_bytes(b, x, 5); }
static void emit_movq_xmm0_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xC0}; buf_bytes(b, x, 5); }
static void emit_movq_xmm1_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xC8}; buf_bytes(b, x, 5); }
static void emit_movq_xmm2_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xD0}; buf_bytes(b, x, 5); }
static void emit_movq_xmm3_rax(Buf *b)  { const uint8_t x[] = {0x66, 0x48, 0x0F, 0x6E, 0xD8}; buf_bytes(b, x, 5); }
static void emit_cvtsi2sd_xmm0_eax(Buf *b) { const uint8_t x[] = {0xF2, 0x0F, 0x2A, 0xC0}; buf_bytes(b, x, 4); }
static void emit_cvttsd2si_eax_xmm0(Buf *b) { const uint8_t x[] = {0xF2, 0x0F, 0x2C, 0xC0}; buf_bytes(b, x, 4); }
                                                        
                                                           
                                         
static void emit_cvtsi2sd_xmm0_rax(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2A, 0xC0}; buf_bytes(b, x, 5); }
static void emit_cvttsd2si_rax_xmm0(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2C, 0xC0}; buf_bytes(b, x, 5); }
                                                                                          
static void emit_cvtsi2sd_xmm0_rcx(Buf *b) { const uint8_t x[] = {0xF2, 0x48, 0x0F, 0x2A, 0xC1}; buf_bytes(b, x, 5); }
static void emit_sse_binop(Buf *b, char op) {
  switch (op) {
    case '+': { const uint8_t x[] = {0xF2, 0x0F, 0x58, 0xC1}; buf_bytes(b, x, 4); return; }                   
    case '-': { const uint8_t x[] = {0xF2, 0x0F, 0x5C, 0xC1}; buf_bytes(b, x, 4); return; }         
    case '*': { const uint8_t x[] = {0xF2, 0x0F, 0x59, 0xC1}; buf_bytes(b, x, 4); return; }         
    case '/': { const uint8_t x[] = {0xF2, 0x0F, 0x5E, 0xC1}; buf_bytes(b, x, 4); return; }         
  }
}
                                                                     
static void emit_xorpd_xmm0_xmm1(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x57, 0xC1}; buf_bytes(b, x, 4); }
                                                                      
static void emit_movapd_xmm1_xmm0(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x28, 0xC8}; buf_bytes(b, x, 4); }                    
static void emit_load_dbl_at_rdx(Buf *b)   { const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x02}; buf_bytes(b, x, 4); }                    
static void emit_store_dbl_at_rdx(Buf *b)  { const uint8_t x[] = {0xF2, 0x0F, 0x11, 0x02}; buf_bytes(b, x, 4); }                    
                                                                          
                                  
static void emit_ucomisd_xmm0_xmm1(Buf *b) { const uint8_t x[] = {0x66, 0x0F, 0x2E, 0xC1}; buf_bytes(b, x, 4); }
static void emit_setnp_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x9B, 0xC0}; buf_bytes(b, x, 3); }
static void emit_setp_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x9A, 0xC0}; buf_bytes(b, x, 3); }                            
static void emit_seta_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x97, 0xC0}; buf_bytes(b, x, 3); }
static void emit_setae_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x93, 0xC0}; buf_bytes(b, x, 3); }
static void emit_setb_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x92, 0xC0}; buf_bytes(b, x, 3); }
static void emit_setbe_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x96, 0xC0}; buf_bytes(b, x, 3); }
static void emit_sete_al(Buf *b)   { const uint8_t x[] = {0x0F, 0x94, 0xC0}; buf_bytes(b, x, 3); }
static void emit_setne_al(Buf *b)  { const uint8_t x[] = {0x0F, 0x95, 0xC0}; buf_bytes(b, x, 3); }
static void emit_movzx_eax_al_now(Buf *b) { const uint8_t x[] = {0x0F, 0xB6, 0xC0}; buf_bytes(b, x, 3); }

                                                                        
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

                                                          
                                                               
                                                          
                                         
static bool cmp_is_uns(Node *n) { return n && ty_uns(n->elem_ty); }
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

static void gen_cmp(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  gen_cmp_flags(c, node);
  int cc = setcc_of(node);
  if (cc) emit_setcc(b, (uint8_t)cc);
  emit_movzx_eax_al(b);
}

                                                      
                                              
                                                                               
                                                                     
                                                              
                                         
                                                                     
                                                
                                        
                              
                                                
                                                        
                                                         
                                                        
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
static bool rev_cond_ok(FuncCtx *c, Node *cond) {
  if (!cond) return true;                                                    
  int k = cond->kind;
  if (k == ND_LT || k == ND_GT || k == ND_LE || k == ND_GE || k == ND_EQ || k == ND_NE)
    return rev_leaf_ok(c, cond->lhs) && rev_leaf_ok(c, cond->rhs);
  return false;
}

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

                                                            
                                                                               
                                                              
                                               
                                                   
                                                                   
                                                                             
                                                                                 
                                                            
                                                  
                                                                     
                                                                  
                                                                         
                                                              
                                                                    
                                          
                                                                 
                                                                 
                                                        
                                                 
                                                    
                                                         
static bool inl_is_param_leaf(Node *n, Node *param) { return n && n->kind == ND_VAR && n == param; }

                                   
static Node *inl_find_param(Node *n, int off) {
  if (!n) return NULL;
  if (n->kind == ND_VAR && n->offset == off) return n;
  Node *r;
  if ((r = inl_find_param(n->lhs, off))) return r;
  if ((r = inl_find_param(n->rhs, off))) return r;
  if ((r = inl_find_param(n->els, off))) return r;
  return NULL;
}

                             
static bool inl_body_ok(Node *e, Node *param) {
  if (!e || !param) return false;
  if (inl_is_param_leaf(e, param)) return true;                                  
  if ((e->kind == ND_ADD || e->kind == ND_SUB) && e->lhs && e->rhs &&                     
      inl_is_param_leaf(e->lhs, param) && e->rhs->kind == ND_NUM)
    return true;
  return false;
}

                                          
                                                                        
                                                             
static void inl_emit_on_eax(FuncCtx *c, Node *e) {
  if (e->kind == ND_VAR) return;                                             
  int v = e->rhs->val;
  if (e->kind == ND_ADD) emit_alu_imm(&c->code, 0, false, v);
  else                   emit_alu_imm(&c->code, 5, false, v);
}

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

                                                
                                                                           
                                                             
                                               
                                                              
                                               
static bool is_direct_var(Node *n) {
  return n && n->kind == ND_VAR && !n->is_ref && !n->is_global;
}

                
                                                   
                                                                  
                                      
                                                   
static void gen_lvalue_addr(FuncCtx *c, Node *lv) {
  Buf *b = &c->code;
  if (lv->kind == ND_DEREF) { gen_expr(c, lv->lhs); return; }
  if (lv->is_global) { emit_lea_g(c, lv->offset); return; }                            
  if (lv->is_ref) slot_load_rax64(b, lv->offset);                         
  else slot_lea_rax(b, lv->offset);
}

                                                         
                                          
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

                                                                
               
                                                                       
                                                  
                                                                               
                                                           
                                                       
                                                          
                                                      
static void emit_mov_rcx_mem_rdx(Buf *b, int off) {                                   
  const uint8_t x[] = {0x48, 0x8B, 0x8A};
  buf_bytes(b, x, 3);
  buf_u32(b, (uint32_t)off);
}
static void emit_mov_mem_rax_rcx(Buf *b, int off) {                                    
  const uint8_t x[] = {0x48, 0x89, 0x88};
  buf_bytes(b, x, 3);
  buf_u32(b, (uint32_t)off);
}
static void emit_mov_cl_mem_rdx(Buf *b, int off) {                                   
  const uint8_t x[] = {0x8A, 0x8A};
  buf_bytes(b, x, 2);
  buf_u32(b, (uint32_t)off);
}
static void emit_mov_mem_rax_cl(Buf *b, int off) {                          
  const uint8_t x[] = {0x88, 0x88};
  buf_bytes(b, x, 2);
  buf_u32(b, (uint32_t)off);
}

                                                                     
                                                                        
                                  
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

                                                       
                                                     
static void emit_struct_zero_at_rax(Buf *b, int size) {
  const uint8_t xor_ecx[] = {0x31, 0xC9};                
  buf_bytes(b, xor_ecx, 2);
  int off = 0;
  for (; off + 8 <= size; off += 8) emit_mov_mem_rax_rcx(b, off);
  for (; off < size; off++) emit_mov_mem_rax_cl(b, off);                        
}

                            
                                                     
                                         
static void gen_struct_zero(FuncCtx *c, Node *node) {
  Buf *b = &c->code;
  int size = c->prog->structs[node->struct_idx].size;
  if (size <= 0) return;
  gen_lvalue_addr(c, node->lhs);                         
  emit_struct_zero_at_rax(b, size);
}

                                                 
                                                         
                             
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

                                                   
                             
                                                    
                                                                      
                                                       
                                 
                                                      
                                                 
                                                                                
static bool dbg_is_container(NodeKind k) {
  return k == ND_BLOCK || k == ND_IF || k == ND_WHILE || k == ND_FOR || k == ND_SWITCH;
}

                                                                    
                                                      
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

static void gen_stmt(FuncCtx *c, Node *node) {
  if (!flint_debug_info || dbg_is_container(node->kind)) { gen_stmt_inner(c, node); return; }
  size_t start = c->code.len;
  gen_stmt_inner(c, node);
  dbg_record(c, node, start, c->code.len);
}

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
