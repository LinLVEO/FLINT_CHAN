                                                                 
  
                                
                                                            
                                                          
                                                                    
                                                                                     
                                                                  
                                                                                    
                                                         
                                                                
                                                                 
                                                  
                                                                    
                                                                     
                                                                  
                                                            
                                                     
                                                         
                            
                                                                       
                                                                    
                                                     
  
                                                                
                                                                 
                                                                         
                                                         
                                            
                                                        
                                                     
                                                 
                                          
  
                                                                    
                                                                 
                                                          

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

                                      
//@fn 1 1e8f810e767f31a365b50e514a0a9b5a34ae2352133a6a8f67a7f48ec484372b #01603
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
                     
//@fn 1 03821bb1835f6405cd4e3d2978e8786f69d2b7c5186dd94866ed9fe19b0a41cf #01604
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
                                                          
//@fn 1 54b2ba189e373e98c1df63c80dae20b19f82e653ef36ba6b410171eedd1994d4 #01605
static void sl_enc_mov_eax_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC0 | (d->regbits << 3)));
}
                                 
//@fn 1 6a9e59faaab03db0f437fd792f56106429f7fc321ec33f0f5bd17b72796e08ea #01606
static void sl_enc_mov_ecx_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_r) buf_byte(b, d->rex_r);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC1 | (d->regbits << 3)));
}
                                                    
                                                     
//@fn 1 c61b2f56e589e6f85b6937bc645d5ba4271a21c23add20473c35bd905fc7899c #01607
static void sl_enc_movsxd_rcx_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  buf_byte(b, (uint8_t)(0x48 | d->rex_b));
  buf_byte(b, 0x63);
  buf_byte(b, (uint8_t)(0xC0 | (1 << 3) | d->regbits));                                
}
                                                          
//@fn 1 b15314895ab158ca798d6ce867a25d63d1424dbbb516bac64ff486c4fba0dd4f #01608
static void sl_enc_mov_reg_eax(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0x89);
  buf_byte(b, (uint8_t)(0xC0 | d->regbits));
}
                                                
//@fn 1 01d1c80104f80e93b60a8ffecd26a91f0f04df899fe8d12900bdcef954abbecf #01609
static void sl_enc_inc_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0xFF);
  buf_byte(b, (uint8_t)(0xC0 | d->regbits));
}
//@fn 1 a277467966e9caae7eae9043de59751258027346f9512870ce2ea21080c39ccf #01610
static void sl_enc_dec_reg(Buf *b, int r) {
  const RegDef *d = &REGS[r];
  if (d->rex_b) buf_byte(b, d->rex_b);
  buf_byte(b, 0xFF);
  buf_byte(b, (uint8_t)(0xC8 | d->regbits));
}
                                                                      
                                                                           
//@fn 1 1d4ba714a9c9c42312b8cf3eb291bdef890635dca1576d5fa2ed8e4fc8c7bb86 #01611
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
                                                          
//@fn 1 722f92e5d14a78bff85f8be89f3727aa70f342f094101c7894869d1763e7d2e5 #01612
static void sl_enc_add_reg_reg(Buf *b, int dst, int src) {
  const RegDef *gd = &REGS[dst], *gs = &REGS[src];
  uint8_t rex = (uint8_t)(gs->rex_r | gd->rex_b);
  if (rex) buf_byte(b, rex);
  buf_byte(b, 0x01);
  buf_byte(b, (uint8_t)(0xC0 | (gs->regbits << 3) | gd->regbits));
}

//@fn 1 8bf41fcb8abb662eb0c1b31fc86b40a926ab7512abf556f6de15101c67832855 #01613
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

                                      
                                   
                                                    
//@fn 1 9c8f042d295bbd7d8e7bf86b2206d8d0017027b1ae6c31e0e057870888c4c0a7 #01614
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

                                                     
//@fn 1 bccfe2eaeb65f6d9e8fab96c732b6f6157b3c5088a0c652e7cecc87a451beb48 #01615
static void sl_stats(int off, int wide, int insns) { slotmap_stats_access(off, wide, insns); }

                                              
                                        
//@fn 1 894363681af8b5cab18baefe1876ed55fbe2da279f3df3d70e5d332adf268d3f #01616
static void sl_reg_reload(SlotLoc *s) {
  if (s->in_reg) return;
  sl_enc_load(g_code, s->reg, s->off);
  s->in_reg = 1; s->dirty = 0;
  g_reloads_now++;
}
                                    
//@fn 1 d0d34ef2b6684d40cc584ab6f4935792afb1f4f2cdf3b5cd490f9ef646ac6401 #01617
static void sl_flush(SlotLoc *s) {
  if (s->kind != SLOTK_REG || !s->in_reg || !s->dirty) return;
  sl_enc_store(g_code, s->reg, s->off);
  s->dirty = 0;
  g_spills_now++;
}
                                  
                                                      
                                          
                                               
                                                     
                                                                       
                                                                            
                                                              
                                                    
                                                     
                       
                                                                  
                                                                           
                                                
                                    
//@fn 1 0b0d9b958068954aaac89a9de3717169ca5106884ce6177d71798c705911f656 #01618
static void sl_demote(SlotLoc *s) {
  if (s->kind != SLOTK_REG) return;
  error("映射层不变量违规：寄存器槽 off=%d 在函数体发射中途被要求降级回内存"
        "（跨路径不可能一致 ⇒ 会静默错值）。修法：取址类把它静态钉死（SF_ADDRESSED），"
        "形态类给对应访问器补寄存器路径 —— 别恢复「先 flush 再降级」的老做法", s->off);
}

                   
//@fn 1 c631d64de398a01031392adc849a1d3e4ac936297e166b579f74effcfd5a4637 #01619
void slotmap_begin_function(Buf *code) {
  g_nsl = 0; g_epoch = 0; g_had_call = 0; g_bb = 1; g_nreg = 0;
  g_code = code;
  g_reloads_now = 0; g_spills_now = 0;
  for (int i = 0; i < BB_REASON_N; i++) g_bb_reasons[i] = 0;
}

//@fn 1 0fcb4854e5af4cef558aed8eafc8f94e21083436e2104d1b0747ed5855b3f9f6 #01620
void slotmap_declare(int off, int ty, unsigned flags) {
  SlotLoc *s = sl_get(off);
  s->ty = ty;
  s->flags |= flags;
}

                                                       
//@fn 1 4eff51bb322f45e5cc69dcd989c51b93feb8e17711b04eba13cd3ccd31a6e1b7 #01621
void slotmap_note_call(void) {
  g_epoch++; g_had_call = 1;
  slotmap_bb_boundary(BB_CALL);
}

                                               
                                                                
                                                                     
                                               
                                                                      
                                                                        
                                                                     
                                                                         
                                                         
                                                                                       
                                                                      
                                                                  
                                                      
                                              
                                                           
                                                    
                                                                            
                               
                                                                                  
                                                                       
                                                                   
                                                                
                                                                 
                                                             
                                                      
                                                                            
                                                      
//@fn 1 e8015b6d889e36716af53060cfe389f57fa63fb3b57ec82b74cf7a1b38a14526 #01622
void slotmap_set_no_regs(int on) { g_no_regs = on ? 1 : 0; }

//@fn 1 731de67a0120c936aade1ebbf1732809ab9b8c28b769bd633e5a54087d431aaa #01623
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

                                  
                                                     
                                                                        
                                                         
                                                                                 
//@fn 1 d31acf22cab8c58a47af5e9c14e052b31f0bbfba4d4cc85754856198d37e9a97 #01624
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

//@fn 1 b37994568f4b006f5dfbc8487e32ae080faf91f93c635445b014801a5b52a32c #01625
int slotmap_slot_needs_load(int off) {
  SlotLoc *s = sl_get(off);
  if (s->kind != SLOTK_REG) return 0;
  return s->in_reg ? 0 : 1;
}

//@fn 1 a74f60ad968451a4b0c5caf72e0aa04c47fb64eb93b1bc6b3e654c24a0e5da27 #01626
int slotmap_regs_allocated(int *out, int cap) {  int n = (g_nreg < cap) ? g_nreg : cap;
  for (int i = 0; i < n; i++) out[i] = i;
  return n;
}

                                                          
//@fn 1 901bf0d90bdfdd4cb75a984178a64dc2d490945232bc2477fee504de29df51e9 #01627
void slotmap_bb_boundary(int reason) {
  g_bb++;
  if (reason >= 0 && reason < BB_REASON_N) g_bb_reasons[reason]++;
}

                                                   
//@fn 1 db7854ce569682378599d29b0303e5bd05199b6869429ac14fd719e2149c333d #01628
void slotmap_flush_all(void) {
  for (int i = 0; i < g_nsl; i++) sl_flush(&g_sl[i]);
}

//@fn 1 65f70ecd0d596abaa9f4517470c9aaebd15af5df3ba3d88cbe4c56734ef84406 #01629
int slotmap_has_call(void) { return g_had_call; }

//@fn 1 913edc08864e3988166324f50f5443dcbdbca06e1055994e805091d8a827ca3d #01630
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

                     
                                                        
                                                              
                                                                  
                                                                          
                                       

                                                             
//@fn 1 178105b3a71f63168226bfc4fadeaed6772a7cf04f6eab8cff5d8ad66855db39 #01631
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

                    
//@fn 1 9938cafba095aed26c5c7ff54dd3db7284f3a1f58cab4eea42ad11daab9c527d #01632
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

                    
//@fn 1 a63cdbf7758e6e5e19b9614d4c7a54b40b9564c45c6418879003c7eb23eda0b0 #01633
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

                                       
//@fn 1 4771639f4cf35c06cd2dc281165221ee48441385c83e6437a7f93c50cfb3103b #01634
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

                                                                          
                                                                
                                                                 
                                                 
                                                          
//@fn 1 f31b3dffb8801f6eff0155649fed9d706f442c27a13248671512fe5e6d6a3d58 #01635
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

                                                                  
//@fn 1 516a8cea225052463fca07e0894ba523347230dd180db9d57e593f2bbd68772c #01636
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

                  
//@fn 1 17fe69c7a84455af358806a0ed8f1390f3834beb5ae6032257eeab5c681d4cf5 #01637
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

                                                               
//@fn 1 e9ef7b1ea317be7402d440ee27f7f392d287913e673571e759d00ad797ab31ed #01638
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

            
//@fn 1 dbee4db50108ea2da10a02bd79dc080d60990f11509440977ba5882ef2ca50a0 #01639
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

                               
//@fn 1 a54daad8370a604e5bd57496b4bdbe85d82060b0e991e1fc856456d701bd518c #01640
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

                               
//@fn 1 f8f0bda16b9c2d41e3e06cbf3cdbc192a5d20f35a4d5c14a366838f2e5bcb196 #01641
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

                                                       
                                                                            
                                             
//@fn 1 c183ffc182817561bce70207828a7b4602e0fdd88fe62a250b762978d12fbd68 #01642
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

                                                               
//@fn 1 99e4615daeb96342daa6ac9003225fc8a3c3dd1a94d8b43d74bf8e65103dfc36 #01643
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
//@fn 1 aef9cd6b93a57ee38347776f71611b628c7a982a925c98f3f3bd94e27ba06cd5 #01644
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

                                                 
//@fn 1 e3c85ac47eeac5167e546f5bf9a47abf3af7d90e364879b2fa3620fbf8d68de2 #01645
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
//@fn 1 5c1d3b2e7d17c36d56fe265f51c0ea7c1b4e398507c8d16001d76824726a923d #01646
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

                                     
                                                                  
                                                        
                    
                                                                 
                                                            
                                                      
                                                            
                                                           
                                        
//@fn 1 69d4c56d3bf75c1ab901bebf1e7c7d9fe6b3b21cf1227d425785b5d6a47249f9 #01647
static void sl_param_keep(int off) {
  SlotLoc *s = sl_get(off);
  if (s && s->kind == SLOTK_REG) { s->in_reg = 0; s->dirty = 0; return; }
  sl_demote(s);
}

//@fn 1 7c368c8a4e7bc124fa8afecacc8fec32a040fddcbaf5f74c65f08493a6438000 #01648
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
//@fn 1 e9f8c1d4166c9f07439bdc91407e13661d5e347b9df975677f4c163eb73346da #01649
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
//@fn 1 7bb6d98f3e1374e27e7225debd49345e8a8363b397f9b591a91b7f686ba8ee0d #01650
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
//@fn 1 ed04b38cb3eac3d74d2c568b38b5247ed38116fdcd4f6806ba4f7bd2676fe405 #01651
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
                 
//@fn 1 79e98833b67f6a8da6db68a5f72d35d7c8bf4d8c9ac711e4e4cffa5309b04a55 #01652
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
//@fn 1 60f0408b8f72f728eaeb81aa26b72bd0654c47ea11532dd3e05903cd5b395c53 #01653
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
//@fn 1 cca4acca651bec0ba1c31eac50a788a44f9bcd2d27e89f9334a0afbde880607d #01654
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
//@fn 1 c76813412adae9416d334b6f2f707c4bda84ed44ff5b73bb1ebb49c7e18ff62e #01655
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

                                                        
//@fn 1 45b87aa9dc248af8add12bd142cd1e4d72dee31ebff0907fe66781fbe75a4b2d #01656
int slotmap_kind_of(int off) { return (int)sl_get(off)->kind; }

//@fn 1 60f28c807d69f4ea6b773b56e0318168f2fc63648270e8436b0afbb140247104 #01657
static SlotLoc *sl_reg_require(int off) {
  SlotLoc *s = sl_get(off);
  if (s->kind != SLOTK_REG)
    error("内部错误：槽 %d 不是寄存器槽（融合路径只能用在寄存器槽上）", off);
  return s;
}

//@fn 1 62f993b587b9a8defed7135ea2b28578e2d6abfd7e64dd06db92d08d4432a25f #01658
void slot_self_add_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 0, imm);                  
  s->dirty = 1;
}

//@fn 1 9c1173a8ae1949dfd7bce05b8895e412317e77bc9fbe3215eb75bf68f1ca0970 #01659
void slot_self_sub_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 5, imm);                  
  s->dirty = 1;
}

//@fn 1 a658e2e3b6f73483658031d78c600ba7624befdb7f3c040a59c4c8cbaeb20466 #01660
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

//@fn 1 25702e736952337bf08ef543e1c16218f288ba8c84f1b6cd75abaf0653fa2f60 #01661
void slot_self_and_imm(Buf *b, int off, int imm) {
  sl_stats(off, 0, 1);
  sl_touch(off, 1, 0);
  SlotLoc *s = sl_reg_require(off);
  if (!s->in_reg) sl_reg_reload(s);
  sl_enc_alu_imm_reg(b, s->reg, 4, imm);                  
  s->dirty = 1;
}

                                        
                                                                       
                                                                           
                                                                    
//@fn 1 6ef2e2d72b3983fe6140cd67c9c5417f40a3fc26414c04ad823b02573d9235db #01662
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

                                     
//@fn 1 0950fd2fe648d74dbff6092bc0f78ae5a99905330c6cbe156c10faa6bd5cb263 #01663
static void sl_elem_access(const ElemAddr *ea, int is_store) {
  sl_stats(ea->base_off, 0, 1);
  sl_touch(ea->base_off, is_store, 0);
}

//@fn 1 3f1321e9fb4c43c24813cf6e52fd75cf54362f6f40044a91b1d212c46ceb3b96 #01664
void slot_elem_lea(Buf *b, const ElemAddr *ea) {
  buf_byte(b, 0x48);                    
  buf_byte(b, 0x8D);                            
  sl_enc_elem_modrm(b, 0, ea);                  
  sl_elem_access(ea, 0);
}

//@fn 1 5ba29c30a9454ecf2eea6a44e2384f5410e94d4d9806195e7387c2379fc10438 #01665
void slot_elem_add_imm(Buf *b, const ElemAddr *ea, int imm) {
  sl_elem_access(ea, 1);
  int imm8ok = (imm >= -128 && imm <= 127);
  if (imm8ok) { buf_byte(b, 0x83); sl_enc_elem_modrm(b, 0, ea); buf_byte(b, (uint8_t)imm); }
  else { buf_byte(b, 0x81); sl_enc_elem_modrm(b, 0, ea); buf_u32(b, (uint32_t)imm); }
}

//@fn 1 3c446bec7c72d843a616c50954871e0e9d989dec949660588f01034d8f11642a #01666
void slot_elem_and_imm(Buf *b, const ElemAddr *ea, int imm) {
  sl_elem_access(ea, 1);
  int imm8ok = (imm >= 0 && imm <= 127);                                             
  if (imm8ok) { buf_byte(b, 0x83); sl_enc_elem_modrm(b, 4, ea); buf_byte(b, (uint8_t)imm); }
  else { buf_byte(b, 0x81); sl_enc_elem_modrm(b, 4, ea); buf_u32(b, (uint32_t)imm); }
}

                                                              
//@fn 1 bd76465d93f5011e15de222c9eb1481990f074f9b5175b75a7fa8e3eb0a74285 #01667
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

//@fn 1 e4a92c6eabdbc7a4c35cfbb4460c207126ec96b4b96db83f3e29c13e1a89856e #01668
void slot_elem_inc(Buf *b, const ElemAddr *ea) {
  sl_elem_access(ea, 1);
  buf_byte(b, 0xFF);                                     
  sl_enc_elem_modrm(b, 0, ea);
}

//@fn 1 4c2962b13a317bb2649b5d068c6ae84af9138b70703565a22dd8369112f4910d #01669
void slot_elem_dec(Buf *b, const ElemAddr *ea) {
  sl_elem_access(ea, 1);
  buf_byte(b, 0xFF);                                     
  sl_enc_elem_modrm(b, 1, ea);
}

                                                          
//@fn 1 ab14171068ed9e820a698f1d320adced22b441febc771598817f1070367cbdcc #01670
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

                                                     
//@fn 1 f63dfe510edc9870bb9c898b1fd72c65087194a3b51ca185914674226ef58fa5 #01671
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

                                    
                                                                                      
                                                                         
                                                                      
                                                   
//@fn 1 133ca3ed00954cc26a4e6db3e61b0647527654c8285153e1628499b59c6495a4 #01672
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

                                                                      
//@fn 1 e25b529736e674a1ccb767140c6baee715185d6f24c3a6cf0abc1bc5f2091b76 #01673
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

                                  
                                                                         
//@fn 1 72829fcedb9ec5b600add64f5197519b591a60cb938d7b7350e4871b734a094c #01674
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

                                  
                                                    
                                               
                                               
                                                                       
//@fn 1 ce98c54cebcadd3df90b903909e470376047f6118ecb7984d52824f9056535fb #01675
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

                                                                               
//@fn 1 21a506d86e0939c55e4cd0a782cd7c597dda96653bb968961f6097b22e09d62f #01676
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
