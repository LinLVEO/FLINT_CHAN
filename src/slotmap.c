                                                                 
  
                                
                                                            
                                                          
                                                                    
                                                                                     
                                                                  
                                                                                    
                                                         
                                                                
                                                                 
                                                  
                                                                    
                                                                     
                                                                  
                                                            
                                                     
                                                         
                            
                                                                       
                                                                    
                                                     
  
                                                                
                                                                 
                                                                         
                                                         
                                            
                                                        
                                                     
                                                 
                                          
  
                                                                    
                                                                 
                                                          

#include <stdio.h>
#include <stdlib.h>

#include "flint.h"
#include "slotmap.h"

                                                 
typedef struct {
  int off;                                  
  int ty;                                                         
  unsigned kind;                                                         
  unsigned flags;                 
  unsigned loads;                 
  unsigned stores;           
  int epoch_last;                            
  int bb_first;                                
  int touched;                  
                     
  int reg;                                                   
  int in_reg;                                                
  int dirty;                                             
} SlotLoc;

static SlotLoc *g_sl = NULL;
static int g_nsl = 0, g_slcap = 0;
static int g_epoch = 0;                        
static int g_had_call = 0;               
static int g_bb = 1;                                   
static int g_bb_reasons[BB_REASON_N];                
static Buf *g_code = NULL;                             
static int g_nreg = 0;                      
                                             
                                                 
                                                
                                                             
static int g_no_regs = 0;
static unsigned long g_reloads_now = 0, g_spills_now = 0;                 

                                                                         
                                                                             
                                                                   
typedef struct { int regbits; uint8_t rex_r; uint8_t rex_b; const char *name; } RegDef;
static const RegDef REGS[] = {
  { 3, 0x00, 0x00, "rbx" },
  { 4, 0x44, 0x41, "r12" },
  { 5, 0x44, 0x41, "r13" },
  { 6, 0x44, 0x41, "r14" },
  { 7, 0x44, 0x41, "r15" },
  { 6, 0x00, 0x00, "rsi" },                                                                       
  { 7, 0x00, 0x00, "rdi" },                                                        
};
                                             
                                                                     
                                                            
                                                  
                                                                  
                                    
                    
                                                                               
                                                              
                                                                           
                                                                      
                                                              
                                                                             
                                                               
                                                                
                                                                        
#define SLOT_REG_POOL 7

                                      
static void sl_enc_load(Buf *b, int r, int off) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  if (off <= 127) {
    buf_byte(b, 0x8B);
    buf_byte(b, (uint8_t)(0x45 | (d->regbits << 3)));
    buf_byte(b, (uint8_t)(-off & 0xFF));
  } else {
    buf_byte(b, 0x8B);
    buf_byte(b, (uint8_t)(0x85 | (d->regbits << 3)));
    buf_u32(b, (uint32_t)(-off));
  }
}
                     
static void sl_enc_store(Buf *b, int r, int off) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  if (off <= 127) {
    buf_byte(b, 0x89);
    buf_byte(b, (uint8_t)(0x45 | (d->regbits << 3)));
    buf_byte(b, (uint8_t)(-off & 0xFF));
  } else {
    buf_byte(b, 0x89);
    buf_byte(b, (uint8_t)(0x85 | (d->regbits << 3)));
    buf_u32(b, (uint32_t)(-off));
  }
}
                                                          
static void sl_enc_mov_eax_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC0 | (d->regbits << 3)));
}
                                 
static void sl_enc_mov_ecx_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC1 | (d->regbits << 3)));
}
                                                    
                                                     
static void sl_enc_movsxd_rcx_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  buf_byte(b, (uint8_t)(0x48 | d->rex_b));
  buf_byte(b, 0x63);
  buf_byte(b, (uint8_t)(0xC0 | (1 << 3) | d->regbits));                                
}
                                                          
static void sl_enc_mov_reg_eax(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC0 | d->regbits));
}
                                                
static void sl_enc_inc_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0xFF);
  buf_byte(b, (uint8_t)(0xC0 | d->regbits));
}
static void sl_enc_dec_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0xFF);
  buf_byte(b, (uint8_t)(0xC8 | d->regbits));
}
                                                                      
                                                                           
static void sl_enc_alu_imm_reg(Buf *b, int r, int d, int imm) {
  const RegDef *g = &REGS[r];
  int imm8ok = (imm >= -128 && imm <= 127);
  if (d == 4) imm8ok = imm8ok && (imm >= 0);                      
  if (g->rex_b) buf_byte(b, g->rex_b);
  if (imm8ok) {
    buf_byte(b, 0x83);
    buf_byte(b, (uint8_t)(0xC0 | (d << 3) | g->regbits));
    buf_byte(b, (uint8_t)imm);
  } else {
    buf_byte(b, 0x81);
    buf_byte(b, (uint8_t)(0xC0 | (d << 3) | g->regbits));
    buf_u32(b, (uint32_t)imm);
  }
}
                                                          
static void sl_enc_add_reg_reg(Buf *b, int dst, int src) {
  const RegDef *gd = &REGS[dst], *gs = &REGS[src];
  uint8_t rex = (uint8_t)(gs->rex_r | gd->rex_b);
  if (rex) buf_byte(b, rex);
  buf_byte(b, 0x01);
  buf_byte(b, (uint8_t)(0xC0 | (gs->regbits << 3) | gd->regbits));
}

static SlotLoc *sl_get(int off) {
  for (int i = 0; i < g_nsl; i++) if (g_sl[i].off == off) return &g_sl[i];
  if (g_nsl == g_slcap) {
    int cap = g_slcap ? g_slcap * 2 : 32;
    SlotLoc *p = realloc(g_sl, (size_t)cap * sizeof(SlotLoc));
    if (!p) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    g_sl = p; g_slcap = cap;
  }
  SlotLoc *s = &g_sl[g_nsl++];
  s->off = off; s->ty = TY_INT; s->kind = SLOTK_MEM; s->flags = 0;
  s->loads = 0; s->stores = 0; s->epoch_last = 0; s->bb_first = 0; s->touched = 0;
  s->reg = -1; s->in_reg = 0; s->dirty = 0;
  return s;
}

                                      
                                   
                                                    
static SlotLoc *sl_touch(int off, int is_store, int wide) {
  SlotLoc *s = sl_get(off);
  if (is_store) s->stores++; else s->loads++;
  if (wide) s->flags |= SF_WIDE;
  if (s->touched) {
    if (s->epoch_last != g_epoch) s->flags |= SF_CROSSCALL;
    if (s->bb_first != g_bb)     s->flags |= SF_MULTIBB;
  } else {
    s->bb_first = g_bb;
  }
  s->touched = 1;
  s->epoch_last = g_epoch;
  return s;
}

                                                     
static void sl_stats(int off, int wide, int insns) { slotmap_stats_access(off, wide, insns); }

                                              
                                        
static void sl_reg_reload(SlotLoc *s) {
  if (s->in_reg) return;
  sl_enc_load(g_code, s->reg, s->off);
  s->in_reg = 1; s->dirty = 0;
  g_reloads_now++;
}
                                    
static void sl_flush(SlotLoc *s) {
  if (s->kind != SLOTK_REG || !s->in_reg || !s->dirty) return;
  sl_enc_store(g_code, s->reg, s->off);
  s->dirty = 0;
  g_spills_now++;
}
                                  
                                                      
                                          
                                               
                                                     
                                                                       
                                                                            
                                                              
                                                    
                                                     
                       
                                                                  
                                                                           
                                                
                                    
static void sl_demote(SlotLoc *s) {
  if (s->kind != SLOTK_REG) return;
  error("映射层不变量违规：寄存器槽 off=%d 在函数体发射中途被要求降级回内存"
        "（跨路径不可能一致 ⇒ 会静默错值）。修法：取址类把它静态钉死（SF_ADDRESSED），"
        "形态类给对应访问器补寄存器路径 —— 别恢复「先 flush 再降级」的老做法", s->off);
}

                   
void slotmap_begin_function(Buf *code) {
  g_nsl = 0; g_epoch = 0; g_had_call = 0; g_bb = 1; g_nreg = 0;
  g_code = code;
  g_reloads_now = 0; g_spills_now = 0;
  for (int i = 0; i < BB_REASON_N; i++) g_bb_reasons[i] = 0;
}

void slotmap_declare(int off, int ty, unsigned flags) {
  SlotLoc *s = sl_get(off);
  s->ty = ty;
  s->flags |= flags;
}

                                                       
void slotmap_note_call(void) {
  g_epoch++; g_had_call = 1;
  slotmap_bb_boundary(BB_CALL);
}

                                               
                                                                
                                                                     
                                               
                                                                      
                                                                        
                                                                     
                                                                         
                                                         
                                                                                       
                                                                      
                                                                  
                                                      
                                              
                                                           
                                                    
                                                                            
                               
                                                                                  
                                                                       
                                                                   
                                                                
                                                                 
                                                             
                                                      
                                                                            
                                                      
void slotmap_set_no_regs(int on) { g_no_regs = on ? 1 : 0; }

int slotmap_plan_regs(int has_call) {
  g_nreg = 0;
  if (g_no_regs) return 0;                                    
  (void)has_call;                                                  
  for (int i = 0; i < g_nsl; i++) {
    SlotLoc *s = &g_sl[i];
    if (s->kind != SLOTK_MEM || s->ty != TY_INT) continue;
    if (s->flags & SF_NOREG) continue;               
    if (s->flags & SF_ADDRESSED)                                            
      error("映射层不变量违规：槽 off=%d 被取过地址却仍被选成寄存器槽（生成层申报漏了 SF_NOREG）"
            "—— 取址的槽必须全程在内存，否则别的路径会读到没初始化的内存槽（见 sl_demote 说明）", s->off);
    if (g_nreg >= SLOT_REG_POOL) break;
    s->kind = SLOTK_REG;
    s->reg = g_nreg++;
    s->in_reg = 0; s->dirty = 0;
  }
  return g_nreg;
}

                                  
                                                     
                                                                        
                                                         
                                                                                 
void slotmap_promote_params(void) {
  if (g_no_regs) return;
  for (int i = 0; i < g_nsl; i++) {
    SlotLoc *s = &g_sl[i];
    if (s->kind != SLOTK_REG) continue;
    if (!(s->flags & SF_PARAM)) continue;
    if (s->in_reg) continue;
    sl_enc_load(g_code, s->reg, s->off);
    s->in_reg = 1;
    s->dirty = 0;
  }
}

int slotmap_slot_needs_load(int off) {
  SlotLoc *s = sl_get(off);
  if (s->kind != SLOTK_REG) return 0;
  return s->in_reg ? 0 : 1;
}

int slotmap_regs_allocated(int *out, int cap) {  int n = (g_nreg < cap) ? g_nreg : cap;
  for (int i = 0; i < n; i++) out[i] = i;
  return n;
}

                                                          
void slotmap_bb_boundary(int reason) {
  g_bb++;
  if (reason >= 0 && reason < BB_REASON_N) g_bb_reasons[reason]++;
}

                                                   
void slotmap_flush_all(void) {
  for (int i = 0; i < g_nsl; i++) sl_flush(&g_sl[i]);
}

int slotmap_has_call(void) { return g_had_call; }

void slotmap_summary(SlotSummary *out) {
  out->slots = g_nsl; out->addressed = 0; out->crosscall = 0; out->multibb = 0;
  out->managed = 0; out->aggregate = 0; out->param = 0; out->scratch = 0;
  out->candidates = 0; out->cand_block = 0; out->has_call = g_had_call; out->bb = g_bb;
  out->reg_slots = 0; out->reloads = (int)g_reloads_now; out->spills = (int)g_spills_now;
  for (int i = 0; i < BB_REASON_N; i++) out->bb_reasons[i] = g_bb_reasons[i];
  for (int i = 0; i < g_nsl; i++) {
    SlotLoc *s = &g_sl[i];
    if (s->flags & SF_ADDRESSED) out->addressed++;
    if (s->flags & SF_CROSSCALL) out->crosscall++;
    if (s->flags & SF_MULTIBB)   out->multibb++;
    if (s->flags & SF_MANAGED)   out->managed++;
    if (s->flags & SF_AGGREGATE) out->aggregate++;
    if (s->flags & SF_PARAM)     out->param++;
    if (s->flags & SF_SCRATCH)   out->scratch++;
    if (s->kind == SLOTK_REG)    out->reg_slots++;
    if (s->kind != SLOTK_MEM || s->ty != TY_INT) continue;
                                                     
    if (!(s->flags & (SF_PINNED & ~(unsigned)(SF_MULTIBB | SF_CROSSCALL)))) out->cand_block++;
                                
    if (!(s->flags & SF_PINNED)) out->candidates++;
  }
}

                     
                                                        
                                                              
                                                                  
                                                                          
                                       

                                                             
void slot_lea_rax(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 0, 0);                                
  s->flags |= SF_ADDRESSED;
  sl_demote(s);                                                     
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x8D, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x8D); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                    
void slot_load_eax(Buf *b, int off) {
  sl_stats(off, 0, 1);
  SlotLoc *s = sl_touch(off, 0, 0);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_mov_eax_reg(b, s->reg);
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0x8B, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x8B); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                    
void slot_store_eax(Buf *b, int off) {
  sl_stats(off, 0, 1);
  SlotLoc *s = sl_touch(off, 1, 0);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_mov_reg_eax(b, s->reg);
    s->dirty = 1;
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0x89, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x89); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                                       
void slot_load_ecx(Buf *b, int off) {
  sl_stats(off, 0, 1);
  SlotLoc *s = sl_touch(off, 0, 0);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_mov_ecx_reg(b, s->reg);
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0x8B, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x8B); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                                                          
                                                                
                                                                 
                                                 
                                                          
void slot_load_rcx64(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 0, 1);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_movsxd_rcx_reg(b, s->reg);
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x63, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x63); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                                                  
void slot_load_rax64(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 0, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x8B, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x8B); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                  
void slot_store_rax64(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 1, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x89, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x89); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                                                               
void slot_load_byte(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 0, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0x0F, 0xB6, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x0F); buf_byte(b, 0xB6); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

            
void slot_store_byte(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 1, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0x88, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x88); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                               
void slot_load_dbl(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 0, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0xF2, 0x0F, 0x10, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 5);
  } else {
    buf_byte(b, 0xF2); buf_byte(b, 0x0F); buf_byte(b, 0x10); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                               
void slot_store_dbl(Buf *b, int off) {
  sl_stats(off, 1, 1);
  SlotLoc *s = sl_touch(off, 1, 1);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0xF2, 0x0F, 0x11, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 5);
  } else {
    buf_byte(b, 0xF2); buf_byte(b, 0x0F); buf_byte(b, 0x11); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}

                                                       
                                                                            
                                             
void slot_store_dbl_xmm(Buf *b, int off, int xi) {
  SlotLoc *s = sl_touch(off, 1, 1);
  s = sl_get(off);
  sl_demote(s);
  uint8_t modrm8  = (uint8_t)(0x45 | (xi << 3));
  uint8_t modrm32 = (uint8_t)(0x85 | (xi << 3));
  if (off <= 127) {
    const uint8_t x[] = {0xF2, 0x0F, 0x11, modrm8, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 5);
  } else {
    buf_byte(b, 0xF2); buf_byte(b, 0x0F); buf_byte(b, 0x11); buf_byte(b, modrm32); buf_u32(b, (uint32_t)(-off));
  }
}

                                                               
void slot_inc_mem(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 1, 0);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_inc_reg(b, s->reg);
    s->dirty = 1;
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0xFF, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0xFF); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_dec_mem(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 1, 0);
  if (s->kind == SLOTK_REG) {
    sl_reg_reload(s);
    sl_enc_dec_reg(b, s->reg);
    s->dirty = 1;
    return;
  }
  if (off <= 127) {
    const uint8_t x[] = {0xFF, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0xFF); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                                 
void slot_inc_byte(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 1, 0);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0xFE, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0xFE); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_dec_byte(Buf *b, int off) {
  SlotLoc *s = sl_touch(off, 1, 0);
  s = sl_get(off);
  sl_demote(s);
  if (off <= 127) {
    const uint8_t x[] = {0xFE, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0xFE); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                     
                                                                  
                                                        
                    
                                                                 
                                                            
                                                      
                                                            
                                                           
                                        
static void sl_param_keep(int off) {
  SlotLoc *s = sl_get(off);
  if (s && s->kind == SLOTK_REG) { s->in_reg = 0; s->dirty = 0; return; }
  sl_demote(s);
}

void slot_store_rcx64(Buf *b, int off) {
  sl_touch(off, 1, 1);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x89, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x89); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_rdx64(Buf *b, int off) {
  sl_touch(off, 1, 1);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x89, 0x55, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x89); buf_byte(b, 0x95); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_r8_64(Buf *b, int off) {
  sl_touch(off, 1, 1);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x4C, 0x89, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x4C); buf_byte(b, 0x89); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_r9_64(Buf *b, int off) {
  sl_touch(off, 1, 1);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x4C, 0x89, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x4C); buf_byte(b, 0x89); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}
                 
void slot_store_ecx(Buf *b, int off) {
  sl_touch(off, 1, 0);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x89, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x89); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_edx(Buf *b, int off) {
  sl_touch(off, 1, 0);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x89, 0x55, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 3);
  } else {
    buf_byte(b, 0x89); buf_byte(b, 0x95); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_r8d(Buf *b, int off) {
  sl_touch(off, 1, 0);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x44, 0x89, 0x45, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x44); buf_byte(b, 0x89); buf_byte(b, 0x85); buf_u32(b, (uint32_t)(-off));
  }
}
void slot_store_r9d(Buf *b, int off) {
  sl_touch(off, 1, 0);
  sl_param_keep(off);
  if (off <= 127) {
    const uint8_t x[] = {0x44, 0x89, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x44); buf_byte(b, 0x89); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                                        
int slotmap_kind_of(int off) { return (int)sl_get(off)->kind; }

static SlotLoc *sl_reg_require(int off) {
  SlotLoc *s = sl_get(off);
  if (s->kind != SLOTK_REG)
    error("内部错误：槽 %d 不是寄存器槽（融合路径只能用在寄存器槽上）", off);
  return s;
}

void slot_self_add_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 0, imm);                  
  s->dirty = 1;
}

void slot_self_sub_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 5, imm);                  
  s->dirty = 1;
}

void slot_self_add_slot(Buf *b, int off, int other) {
  sl_stats(off, 0, 1);
  sl_stats(other, 0, 1);
  sl_touch(off, 1, 0);
  sl_touch(other, 0, 0);
  SlotLoc *s = sl_reg_require(off);
  SlotLoc *o = sl_reg_require(other);
  if (!s->in_reg) sl_reg_reload(s);
  if (!o->in_reg) sl_reg_reload(o);
  sl_enc_add_reg_reg(b, s->reg, o->reg);                    
  s->dirty = 1;
}

void slot_self_and_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 4, imm);                  
  s->dirty = 1;
}

                                        
                                                                       
                                                                           
                                                                    
static void sl_enc_elem_modrm(Buf *b, int mod_reg, const ElemAddr *ea) {
  if (ea->has_idx) {
    int d = -ea->base_off;
    int sbits;
    switch (ea->scale) {
      case 1: sbits = 0; break;
      case 2: sbits = 1; break;
      case 4: sbits = 2; break;
      case 8: sbits = 3; break;
      default: error("内部错误：SIB 步长只支持 1/2/4/8（收到 %d）", ea->scale); return;
    }
    if (d >= -128 && d <= 127) {
      buf_byte(b, (uint8_t)(0x44 | (mod_reg << 3)));                        
      buf_byte(b, (uint8_t)((sbits << 6) | 0x05));                                    
      buf_byte(b, (uint8_t)(d & 0xFF));
    } else {
      buf_byte(b, (uint8_t)(0x84 | (mod_reg << 3)));            
      buf_byte(b, (uint8_t)((sbits << 6) | 0x05));
      buf_u32(b, (uint32_t)d);
    }
    return;
  }
  int d = -ea->base_off + ea->cidx * ea->scale;
  if (d >= -128 && d <= 127) {
    buf_byte(b, (uint8_t)(0x45 | (mod_reg << 3)));                          
    buf_byte(b, (uint8_t)(d & 0xFF));
  } else {
    buf_byte(b, (uint8_t)(0x85 | (mod_reg << 3)));              
    buf_u32(b, (uint32_t)d);
  }
}

                                     
static void sl_elem_access(const ElemAddr *ea, int is_store) {
  sl_stats(ea->base_off, 0, 1);
  sl_touch(ea->base_off, is_store, 0);
}

void slot_elem_lea(Buf *b, const ElemAddr *ea) {
  buf_byte(b, 0x48);                    
  buf_byte(b, 0x8D);                            
  sl_enc_elem_modrm(b, 0, ea);                  
  sl_elem_access(ea, 0);
}

void slot_elem_add_imm(Buf *b, const ElemAddr *ea, int imm) {
  sl_elem_access(ea, 1);
  int imm8ok = (imm >= -128 && imm <= 127);
  if (imm8ok) { buf_byte(b, 0x83); sl_enc_elem_modrm(b, 0, ea); buf_byte(b, (uint8_t)imm); }
  else { buf_byte(b, 0x81); sl_enc_elem_modrm(b, 0, ea); buf_u32(b, (uint32_t)imm); }
}

void slot_elem_and_imm(Buf *b, const ElemAddr *ea, int imm) {
  sl_elem_access(ea, 1);
  int imm8ok = (imm >= 0 && imm <= 127);                                             
  if (imm8ok) { buf_byte(b, 0x83); sl_enc_elem_modrm(b, 4, ea); buf_byte(b, (uint8_t)imm); }
  else { buf_byte(b, 0x81); sl_enc_elem_modrm(b, 4, ea); buf_u32(b, (uint32_t)imm); }
}

                                                              
void slot_elem_add_slot(Buf *b, const ElemAddr *ea, int src_off) {
  sl_stats(src_off, 0, 1);
  sl_touch(src_off, 0, 0);
  SlotLoc *s = sl_reg_require(src_off);
  if (!s->in_reg) sl_reg_reload(s);
  const RegDef *g = &REGS[s->reg];
  if (g->rex_r) buf_byte(b, g->rex_r);                  
  buf_byte(b, 0x01);                                      
  sl_enc_elem_modrm(b, g->regbits, ea);
  sl_elem_access(ea, 1);
}

void slot_elem_inc(Buf *b, const ElemAddr *ea) {
  sl_elem_access(ea, 1);
  buf_byte(b, 0xFF);                                     
  sl_enc_elem_modrm(b, 0, ea);
}

void slot_elem_dec(Buf *b, const ElemAddr *ea) {
  sl_elem_access(ea, 1);
  buf_byte(b, 0xFF);                                     
  sl_enc_elem_modrm(b, 1, ea);
}

                                                          
void slot_elem_add_to_reg(Buf *b, const ElemAddr *ea, int dst_off) {
  sl_stats(dst_off, 0, 1);
  sl_touch(dst_off, 1, 0);
  SlotLoc *s = sl_reg_require(dst_off);
  if (!s->in_reg) sl_reg_reload(s);                                              
  const RegDef *g = &REGS[s->reg];
  if (g->rex_r) buf_byte(b, g->rex_r);
  buf_byte(b, 0x03);                                               
  sl_enc_elem_modrm(b, g->regbits, ea);
  s->dirty = 1;
}

                                                     
void slot_load_ptr_rcx64(Buf *b, int off) {
  sl_stats(off, 1, 1);
  sl_touch(off, 0, 1);
  sl_demote(sl_get(off));
  if (off <= 127) {
    const uint8_t x[] = {0x48, 0x8B, 0x4D, (uint8_t)(-off & 0xFF)};
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x8B); buf_byte(b, 0x8D); buf_u32(b, (uint32_t)(-off));
  }
}

                                    
                                                                                      
                                                                         
                                                                      
                                                   
void slot_lea_ptr_disp_rax(Buf *b, long disp) {
  if (disp >= -128 && disp <= 127) {
    const uint8_t x[] = {0x48, 0x8D, 0x41, (uint8_t)(disp & 0xFF)};                        
    buf_bytes(b, x, 4);
  } else {
    buf_byte(b, 0x48); buf_byte(b, 0x8D);
    buf_byte(b, 0x81);                                                        
    buf_u32(b, (uint32_t)disp);
  }
}

                                                                      
void slot_lea_ptr_idx_rax(Buf *b, int scale) {
  int sbits;
  switch (scale) {
    case 1: sbits = 0; break;
    case 2: sbits = 1; break;
    case 4: sbits = 2; break;
    case 8: sbits = 3; break;
    default: error("内部错误：SIB 步长只支持 1/2/4/8（收到 %d）", scale); return;
  }
  buf_byte(b, 0x48);                                            
  buf_byte(b, 0x8D);                                          
  buf_byte(b, 0x04);                                                                      
  buf_byte(b, (uint8_t)((sbits << 6) | 0x00 | 0x01));                                  
}

                                  
                                                                         
static void sl_enc_reg_mem(Buf *b, const RegDef *g, int off, uint8_t op) {
  if (g->rex_r) buf_byte(b, g->rex_r);
  buf_byte(b, op);
  if (off <= 127) {
    buf_byte(b, (uint8_t)(0x45 | (g->regbits << 3)));
    buf_byte(b, (uint8_t)(-off & 0xFF));
  } else {
    buf_byte(b, (uint8_t)(0x85 | (g->regbits << 3)));
    buf_u32(b, (uint32_t)(-off));
  }
}
                                                        
static const RegDef SL_ECX = { 1, 0x00, 0x00, "ecx" };

                                  
                                                    
                                               
                                               
                                                                       
bool slot_cmp_slots(Buf *b, int lhs_off, int rhs_off) {
  SlotLoc *l = sl_get(lhs_off), *r = sl_get(rhs_off);
  int lreg = (l->kind == SLOTK_REG), rreg = (r->kind == SLOTK_REG);
  if (lreg && !l->in_reg) sl_reg_reload(l);
  if (rreg && !r->in_reg) sl_reg_reload(r);
  sl_stats(lhs_off, 0, 1); sl_touch(lhs_off, 0, 0);
  sl_stats(rhs_off, 0, 1); sl_touch(rhs_off, 0, 0);
  if (lreg) {
    const RegDef *gl = &REGS[l->reg];
    if (rreg) {
      const RegDef *gr = &REGS[r->reg];
      uint8_t rex = (uint8_t)(gr->rex_r | gl->rex_b);                                         
      if (rex) buf_byte(b, rex);
      buf_byte(b, 0x39);
      buf_byte(b, (uint8_t)(0xC0 | (gr->regbits << 3) | gl->regbits));
    } else {
      sl_enc_reg_mem(b, gl, rhs_off, 0x3B);                                 
    }
    return true;
  }
  if (rreg) { sl_enc_reg_mem(b, &REGS[r->reg], lhs_off, 0x39); return true; }                       
                                              
  sl_enc_reg_mem(b, &SL_ECX, rhs_off, 0x8B);                                 
  sl_enc_reg_mem(b, &SL_ECX, lhs_off, 0x39);                                 
  return true;
}

                                                                               
bool slot_cmp_slot_imm(Buf *b, int off, int imm) {
  SlotLoc *s = sl_get(off);
  int imm8ok = (imm >= -128 && imm <= 127);
  sl_stats(off, 0, 1); sl_touch(off, 0, 0);
  if (s->kind == SLOTK_REG) {
    if (!s->in_reg) sl_reg_reload(s);
    const RegDef *g = &REGS[s->reg];
    if (g->rex_b) buf_byte(b, g->rex_b);
    if (imm8ok) {
      buf_byte(b, 0x83);
      buf_byte(b, (uint8_t)(0xC0 | (7 << 3) | g->regbits));              
      buf_byte(b, (uint8_t)imm);
    } else {
      buf_byte(b, 0x81);
      buf_byte(b, (uint8_t)(0xC0 | (7 << 3) | g->regbits));
      buf_u32(b, (uint32_t)imm);
    }
    return true;
  }
                                                                
                                                                      
                                                                         
  if (imm8ok && off <= 127) {
    const uint8_t x[] = {0x83, 0x7D, (uint8_t)(-off & 0xFF), (uint8_t)imm};                               
    buf_bytes(b, x, 4);
  } else if (off <= 127) {
    buf_byte(b, 0x81); buf_byte(b, 0x7D); buf_byte(b, (uint8_t)(-off & 0xFF)); buf_u32(b, (uint32_t)imm);
  } else {
    buf_byte(b, 0x81); buf_byte(b, 0xBD); buf_u32(b, (uint32_t)(-off)); buf_u32(b, (uint32_t)imm);
  }
  return true;
}
