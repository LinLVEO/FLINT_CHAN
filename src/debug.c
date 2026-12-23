                                                                       
  
                                 
                                                         
                                                       
                                                                                           
                                                           
                                                                 
                                                            
                                               
                                                                 
                                             
                                                   
  
                                                    
                                                                                        
                                                                                             
                                                                             
                                                       
                                                                                  
  
                                                                      
                                                     

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>                                         

#include "flint.h"

                           
#define DW_TAG_compile_unit   0x11
#define DW_AT_name            0x03
#define DW_AT_stmt_list       0x10
#define DW_AT_low_pc          0x11
#define DW_AT_high_pc         0x12
#define DW_AT_language        0x13
#define DW_AT_comp_dir        0x1b
#define DW_AT_producer        0x25
#define DW_FORM_addr          0x01
#define DW_FORM_data8         0x07
#define DW_FORM_string        0x08
#define DW_FORM_data1         0x0b
#define DW_FORM_sec_offset    0x17
#define DW_FORM_udata         0x0f
#define DW_CHILDREN_no        0x00
#define DW_LANG_C99           0x0c
#define DW_UT_compile         0x01

#define DW_LNS_copy           1
#define DW_LNS_advance_pc     2
#define DW_LNS_advance_line   3
#define DW_LNS_set_file       4
#define DW_LNE_end_sequence   1
#define DW_LNE_set_address    2

#define DW_LNCT_path              1
#define DW_LNCT_directory_index   2

#define LINE_BASE   (-5)
#define LINE_RANGE  14
#define OPCODE_BASE 13

                                  
//@fn 1 61d1184be19f3d837dc268a605badc8a4854f2ccb84b41e86e2f970b17908b66 #01349
static void u8_(Buf *b, unsigned v) { buf_byte(b, (uint8_t)(v & 0xFF)); }
//@fn 1 8d9ffcffa862cca8a22d4a6167cdf8dab766a74600afd3b5069385869b23e6b6 #01350
static void u16_(Buf *b, unsigned v) { u8_(b, v); u8_(b, v >> 8); }
//@fn 1 69ad6806b1839a8808a686eec92f8021f268362ad4b6ef73619fca6248a37467 #01351
static void u32_(Buf *b, unsigned long v) { u16_(b, (unsigned)v); u16_(b, (unsigned)(v >> 16)); }

//@fn 1 2bce0f3bdb2e5334d627cb2ac005ccb84a034d6c4ef5838ac66b49d5a0d01508 #01352
static void uleb(Buf *b, unsigned long v) {
  do {
    uint8_t byte = (uint8_t)(v & 0x7F);
    v >>= 7;
    if (v) byte |= 0x80;
    buf_byte(b, byte);
  } while (v);
}

//@fn 1 2539c3a0516f701799639dc09be45e196d4aec62fdd79d4d4a816d3a9c59d3fa #01353
static void sleb(Buf *b, long v) {
  int more = 1;
  while (more) {
    uint8_t byte = (uint8_t)(v & 0x7F);
    int sign = (byte & 0x40) != 0;
    v >>= 7;
    if ((v == 0 && !sign) || (v == -1 && sign)) more = 0;
    else byte |= 0x80;
    buf_byte(b, byte);
  }
}

//@fn 1 536806a15b7c4189e4c8569ce70627b28d1b157eb76115c160e74924c73976b1 #01354
static void cstr(Buf *b, const char *s) {
  const char *p = s ? s : "";
  buf_bytes(b, (const uint8_t *)p, strlen(p));
  buf_byte(b, 0);
}

                                                                 
//@fn 1 b9bf2fa077024d9825db514e7b6ef0d332b361e21d1c4ff1e802df5247e729b0 #01355
static const char *main_file(void) {
  const char *f = src_file_count() > 0 ? src_file_name(0) : NULL;
  return f ? f : "<unknown>";
}

                                         
//@fn 1 1d36a368822a998b7dc5e67188b09b41dbeb150106db7301c9842a400d540ee9 #01356
static void split_path(const char *path, char *dir, size_t dcap, char *base, size_t bcap) {
  const char *slash = NULL;
  for (const char *p = path; *p; p++)
    if (*p == '/' || *p == '\\') slash = p;
  if (slash) {
    size_t dl = (size_t)(slash - path);
    if (dl >= dcap) dl = dcap - 1;
    memcpy(dir, path, dl);
    dir[dl] = '\0';
    snprintf(base, bcap, "%s", slash + 1);
  } else {
    snprintf(dir, dcap, ".");
    snprintf(base, bcap, "%s", path);
  }
}

                                                                     
                                                                            
                                              
//@fn 1 61dc7bee95ca26c82e2dcc4367be44935f6da9e055e5e443e0724c38aa532c5c #01357
static void abs_dir(const char *dir, char *out, size_t cap) {
                                                                        
                                           
  size_t n = strlen(dir);
  int absolute = (dir[0] == '/' || dir[0] == '\\' ||
                  (isalpha((unsigned char)dir[0]) && dir[1] == ':'));
  char cwd[512];
  if (!absolute && getcwd(cwd, sizeof(cwd))) {
    if (strcmp(dir, ".") == 0) { dir = cwd; n = strlen(cwd); }
    else {
      size_t a = strlen(cwd);
      if (a + 1 + n < cap) {
        memcpy(out, cwd, a);
        out[a] = '/';
        memcpy(out + a + 1, dir, n);
        out[a + 1 + n] = '\0';
        return;
      }
    }
  }
  if (n >= cap) n = cap - 1;
  memcpy(out, dir, n);
  out[n] = '\0';
}

                                                    
                                                                             
                                                                    
//@fn 1 ef26a9ed37230ab5526e2ef81be10ff3bda9b9fbd1d9a5c205d5ad6a899b8b46 #01358
static int file_table_index(int src_idx) {
  if (src_idx <= 0) return 1;
  return src_idx + 1;
}

                                          
//@fn 1 7d5d5f1bcdcac1eacdfadb30389c228729432649be86afcb2b83590345d03388 #01359
void debug_build_abbrev(Buf *out) {
  buf_init(out);
  uleb(out, 1);                               
  uleb(out, DW_TAG_compile_unit);
  uleb(out, DW_CHILDREN_no);
  uleb(out, DW_AT_name);       uleb(out, DW_FORM_string);
  uleb(out, DW_AT_comp_dir);   uleb(out, DW_FORM_string);
  uleb(out, DW_AT_producer);   uleb(out, DW_FORM_string);
  uleb(out, DW_AT_language);   uleb(out, DW_FORM_data1);
  uleb(out, DW_AT_low_pc);     uleb(out, DW_FORM_addr);
  uleb(out, DW_AT_high_pc);    uleb(out, DW_FORM_data8);
  uleb(out, DW_AT_stmt_list);  uleb(out, DW_FORM_sec_offset);
  uleb(out, 0); uleb(out, 0);                 
  uleb(out, 0);                               
}

                                                          
                                                                      
                                                                                 
//@fn 1 dd3abfad1e7de5acdafadafcb7c392d3923c5d3eede749a5faf460b539a76960 #01360
void debug_build_info(GenResult *gen, uint32_t text_rva, uint32_t line_sec_off, Buf *out) {
  (void)gen;
  (void)text_rva;
  buf_init(out);
  size_t len_at = out->len;
  u32_(out, 0);                                         
  u16_(out, 5);                                           
  u8_(out, DW_UT_compile);                        
  u8_(out, 8);                                       
  u32_(out, 0);                                             
  char dir[512], base[256], adir[512];
  split_path(main_file(), dir, sizeof(dir), base, sizeof(base));
  abs_dir(dir, adir, sizeof(adir));
  uleb(out, 1);                             
  cstr(out, base);                                 
  cstr(out, adir);                                                      
  cstr(out, "hlc (self-hosted, no assembler/linker)");                    
  u8_(out, DW_LANG_C99);                               
                                                               
                                                                                       
                                                                                 
                                    
  unsigned long long low = (unsigned long long)0x140000000ULL + text_rva;
  unsigned long long high = (unsigned long long)gen->code.len;                       
  if (gen->ndbg_funcs > 0) {
    DebugFuncSpan *last = &gen->dbg_funcs[gen->ndbg_funcs - 1];
    high = (unsigned long long)(last->off + last->len);
  }
  for (int k = 0; k < 8; k++) u8_(out, (unsigned)(low >> (8 * k)));
  for (int k = 0; k < 8; k++) u8_(out, (unsigned)(high >> (8 * k)));
  u32_(out, line_sec_off);                              
  buf_patch_u32(out, len_at, (uint32_t)(out->len - (len_at + 4)));
}

                                                   
//@fn 1 8dc2006c4fc028f53a566e2cf927769cf5c919379bc5daf058909680b97b1e74 #01361
void debug_build_line(GenResult *gen, uint32_t text_rva, Buf *out) {
  buf_init(out);
  size_t unit_len_at = out->len;
  u32_(out, 0);                                         
  u16_(out, 5);                                 
  u8_(out, 8);                                       
  u8_(out, 0);                                                
  size_t hdr_len_at = out->len;
  u32_(out, 0);                                           
  u8_(out, 1);                                                     
  u8_(out, 1);                                                             
  u8_(out, 1);                                          
  u8_(out, (unsigned)(LINE_BASE & 0xFF));                          
  u8_(out, LINE_RANGE);                            
  u8_(out, OPCODE_BASE);                            
  {
    static const unsigned std_lens[12] = {0,1,1,1,1,0,0,0,1,0,0,1};
    for (int i = 0; i < 12; i++) u8_(out, std_lens[i]);
  }
  char dir[512], base[256], adir[512];
  split_path(main_file(), dir, sizeof(dir), base, sizeof(base));
  abs_dir(dir, adir, sizeof(adir));
                                                                   
                                              
  int nsrc0 = src_file_count();
  char dirs[64][512];
  int dir_idx[64];
  int ndirs = 0;
  snprintf(dirs[0], sizeof(dirs[0]), "%s", adir);                                  
  ndirs = 1;
  for (int i = 0; i < nsrc0 && i < 64; i++) {
    char d2[512], b2[256];
    const char *nm = src_file_name(i);
    split_path(nm ? nm : "<unknown>", d2, sizeof(d2), b2, sizeof(b2));
    char a2[512];
    abs_dir(d2, a2, sizeof(a2));
    int found = -1;
    for (int k = 0; k < ndirs; k++)
      if (strcmp(dirs[k], a2) == 0) { found = k; break; }
    if (found < 0 && ndirs < 64) { snprintf(dirs[ndirs], sizeof(dirs[0]), "%s", a2); found = ndirs; ndirs++; }
    dir_idx[i] = found < 0 ? 0 : found;
  }
  u8_(out, 1);                                                       
  uleb(out, DW_LNCT_path); uleb(out, DW_FORM_string);
  uleb(out, (unsigned long)ndirs);                        
  for (int k = 0; k < ndirs; k++) cstr(out, dirs[k]);
                                                             
  u8_(out, 2);                                                       
  uleb(out, DW_LNCT_path);             uleb(out, DW_FORM_string);
  uleb(out, DW_LNCT_directory_index);  uleb(out, DW_FORM_udata);
  int nsrc = nsrc0;
  uleb(out, (unsigned long)(nsrc + 1));                          
  cstr(out, base); uleb(out, 0);                            
  cstr(out, base); uleb(out, 0);                                        
  for (int i = 1; i < nsrc; i++) {                                           
    char d2[512], b2[256];
    const char *nm = src_file_name(i);
    split_path(nm ? nm : "<unknown>", d2, sizeof(d2), b2, sizeof(b2));
    cstr(out, b2);
    uleb(out, (unsigned long)dir_idx[i]);
  }
  buf_patch_u32(out, hdr_len_at, (uint32_t)(out->len - (hdr_len_at + 4)));

                                                                       
  int cur_file_entry = 1;                                      
  size_t row = 0;
  for (int f = 0; f < gen->ndbg_funcs; f++) {
    DebugFuncSpan *sp = &gen->dbg_funcs[f];
    size_t fend = sp->off + sp->len;
    if (row >= gen->ndbg_rows || gen->dbg_rows[row].off >= fend) continue;             
                                            
    buf_byte(out, 0); uleb(out, 9); u8_(out, DW_LNE_set_address);
    {
      unsigned long long addr = (unsigned long long)0x140000000ULL + text_rva + sp->off;
      for (int k = 0; k < 8; k++) u8_(out, (unsigned)(addr >> (8 * k)));
    }
    size_t prev_off = sp->off;                                      
    int prev_line = 1;                                 
    while (row < gen->ndbg_rows && gen->dbg_rows[row].off < fend) {
      DebugRow *r = &gen->dbg_rows[row];
                                                   
                                              
      if (r->off < prev_off) { row++; continue; }
      unsigned long daddr = (unsigned long)(r->off - prev_off);
      int dline = r->line - prev_line;
      if (daddr) { u8_(out, DW_LNS_advance_pc); uleb(out, daddr); }
      int fe = file_table_index(r->file);
      if (fe != cur_file_entry) { u8_(out, DW_LNS_set_file); uleb(out, (unsigned long)fe); cur_file_entry = fe; }
      if (dline >= LINE_BASE && dline < LINE_BASE + LINE_RANGE) {
                                                                     
        u8_(out, (unsigned)(OPCODE_BASE + (dline - LINE_BASE)));
      } else {
        if (dline) { u8_(out, DW_LNS_advance_line); sleb(out, dline); }
        u8_(out, DW_LNS_copy);
      }
      prev_off = r->off;
      prev_line = r->line;
      row++;
    }
                                                             
                                                  
    if (fend > prev_off) { u8_(out, DW_LNS_advance_pc); uleb(out, (unsigned long)(fend - prev_off)); }
    buf_byte(out, 0); uleb(out, 1); u8_(out, DW_LNE_end_sequence);                      
  }
  buf_patch_u32(out, unit_len_at, (uint32_t)(out->len - (unit_len_at + 4)));
}

                                               
                                                    
//@fn 1 6c1221a1bce60b6ae83ff541a261b15e54fc94cac779692da7604917b220773f #01362
void debug_build_tsv(GenResult *gen, uint32_t text_rva, uint32_t text_raw_ptr, const char *exe_name, Buf *out) {
  buf_init(out);
  char hdr[512];
  int hn = snprintf(hdr, sizeof(hdr),
      "# FLINT 可审计发射层 TSV（v1.4.11）—— 与产物内 DWARF 行表**同源**（同一张内部表生成，不是两套真值）\n"
      "# exe: %s\n"
      "# 列：src_file\\tsrc_line\\tsection\\toff_in_text\\tva\\tfile_offset\\tbyte_len\n"
      "# 说明：DWARF 行表只给 (地址, 文件, 行)；本表补标准**不提供**的三个维度：字节区间 / 文件偏移 / 所属节。\n"
      "src_file\tsrc_line\tsection\toff_in_text\tva\tfile_offset\tbyte_len\n",
      exe_name ? exe_name : "?");
  if (hn > 0) buf_bytes(out, (const uint8_t *)hdr, (size_t)hn);
  for (size_t i = 0; i < gen->ndbg_rows; i++) {
    DebugRow *r = &gen->dbg_rows[i];
    const char *nm = (r->file >= 0) ? src_file_name(r->file) : NULL;
    char line[1024];
    int n = snprintf(line, sizeof(line), "%s\t%d\t.text\t0x%zX\t0x%llX\t0x%zX\t%zu\n",
                     nm ? nm : "<unknown>", r->line,
                     r->off,
                     (unsigned long long)0x140000000ULL + text_rva + r->off,
                     (size_t)text_raw_ptr + r->off,                                              
                     r->len);
    if (n > 0) buf_bytes(out, (const uint8_t *)line, (size_t)n);
  }
}

                                                                       
                        
                                                                            
                                                                 
                                                         
                                                                      
                                                     
                                                           
                              
                                    
                                                                                       
                                                                            
                                          
                                                                
                                                               
                                                            
                                                                    
                                                               
                                                                                                   
                                                           
                                   
                                                                            
                                                
                                                                 
                                                       
//@fn 1 27db905731b92d1064e0be3cac8aaf60a521e835c1d7fa4ae37c31bbcbbe8afa #01363
static void jstr(Buf *b, const char *s) {
  buf_byte(b, '"');
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  for (; *p; p++) {
    switch (*p) {
      case '"':  buf_bytes(b, (const uint8_t *)"\\\"", 2); break;
      case '\\': buf_bytes(b, (const uint8_t *)"\\\\", 2); break;
      case '\n': buf_bytes(b, (const uint8_t *)"\\n", 2); break;
      case '\r': buf_bytes(b, (const uint8_t *)"\\r", 2); break;
      case '\t': buf_bytes(b, (const uint8_t *)"\\t", 2); break;
      default:
        if (*p < 0x20 || *p >= 0x80) {
                                                                       
                                                                           
                                                                       
                                                            
                                                            
                                                  
          char esc[8];
          snprintf(esc, sizeof(esc), "\\u%04X", (unsigned)*p);
          buf_bytes(b, (const uint8_t *)esc, 6);
        } else {
          buf_byte(b, *p);                                  
        }
    }
  }
  buf_byte(b, '"');
}
//@fn 1 ed31113c417ad9801d966d1f67aaa673bbd4d8cce0df96ac10a94ca8b41b76d5 #01364
static void jraw(Buf *b, const char *s) { buf_bytes(b, (const uint8_t *)s, strlen(s)); }
//@fn 1 56b01a711f2eedef8d2b5cb5203281bd3ff06e26f44f6ee6c07d6bfc41f2a499 #01365
static void jint(Buf *b, long long v) {
  char t[32];
  int n = snprintf(t, sizeof(t), "%lld", v);
  if (n > 0) buf_bytes(b, (const uint8_t *)t, (size_t)n);
}

//@fn 1 c1fd0006b5cb5b611c2383a82a664dba14a25588339c2b2da3386e20e9affe5d #01366
static const char *saved_reg_name(int r) {
  switch (r) {
    case 0: return "rbx";
    case 1: return "r12";
    case 2: return "r13";
    case 3: return "r14";
    case 4: return "r15";
    default: return "?";
  }
}
//@fn 1 4720deb187d9acd2cc8318b178f267090ea09e099bae2f367210b22e646a0376 #01367
static const char *var_kind_name(int k) {
  return k == 1 ? "param" : k == 2 ? "aggregate" : "local";
}

//@fn 1 57d325a51049a17442617bb1aa9981e4409c3437bcfdb096d172b3a2912ea33c #01368
static int cmp_span_ptr(const void *a, const void *b) {
  const DebugFuncSpan *x = *(const DebugFuncSpan *const *)a;
  const DebugFuncSpan *y = *(const DebugFuncSpan *const *)b;
  if (x->off != y->off) return x->off < y->off ? -1 : 1;
  return 0;                         
}
//@fn 1 5031c2efc4783cb0d9516c081ed5a4d1022502535cf5d145e024c676442474f1 #01369
static int cmp_var_ptr(const void *a, const void *b) {
  const DebugVar *x = *(const DebugVar *const *)a;
  const DebugVar *y = *(const DebugVar *const *)b;
  if (x->slot != y->slot) return x->slot < y->slot ? -1 : 1;
  int c = strcmp(x->name ? x->name : "", y->name ? y->name : "");
  return c;
}

//@fn 1 b96d48fd0d4ae50c9124065aa656d3c0ac11a374bac8a782ee93011f0b40029d #01370
void debug_build_map(GenResult *gen, uint32_t text_rva, uint32_t text_raw_ptr,
                     uint32_t data_rva, int full, const char *exe_name, Buf *out) {
  buf_init(out);
  int nf = gen->ndbg_funcs;
  DebugFuncSpan **fs = NULL;
  if (nf > 0) {
    fs = (DebugFuncSpan **)malloc((size_t)nf * sizeof(DebugFuncSpan *));
    if (!fs) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
    for (int i = 0; i < nf; i++) fs[i] = &gen->dbg_funcs[i];
    qsort(fs, (size_t)nf, sizeof(DebugFuncSpan *), cmp_span_ptr);
  }

  jraw(out, "{\n  \"version\": 1,\n  \"exe\": ");
  jstr(out, exe_name ? exe_name : "?");
  jraw(out, ",\n  \"text\": { \"rva\": ");
  jint(out, (long long)text_rva);
  jraw(out, ", \"rawPtr\": ");
  jint(out, (long long)text_raw_ptr);
  jraw(out, " }");
  if (full) {
    jraw(out, ",\n  \"data\": { \"rva\": ");
    jint(out, (long long)data_rva);
    jraw(out, ", \"size\": ");
    jint(out, (long long)gen->data_size);
    jraw(out, " }");
  }
  jraw(out, ",\n  \"functions\": [");

  for (int f = 0; f < nf; f++) {
    DebugFuncSpan *sp = fs[f];
    unsigned long long fstart = (unsigned long long)0x140000000ULL + text_rva + sp->off;
    unsigned long long fend   = fstart + sp->len;
    jraw(out, f ? ",\n    {\n" : "\n    {\n");
    jraw(out, "      \"name\": ");
    jstr(out, sp->name ? sp->name : "?");
    jraw(out, ",\n      \"start\": ");
    jint(out, (long long)fstart);
    jraw(out, ", \"end\": ");
    jint(out, (long long)fend);
    jraw(out, ",\n      \"frame\": { \"size\": ");
    jint(out, (long long)sp->frame_size);
    jraw(out, ", \"pushBytes\": ");
    jint(out, (long long)sp->push_bytes);
    jraw(out, ", \"retAddrOff\": ");
    jint(out, (long long)sp->ret_addr_off);
    jraw(out, ", \"savedRegs\": [");
    for (int k = 0; k < sp->nsaved && k < 8; k++) {
      if (k) jraw(out, ",");
      jraw(out, "\"");
      jraw(out, saved_reg_name(sp->saved_regs[k]));
      jraw(out, "\"");
    }
    jraw(out, "],\n                 \"prologue\": { \"start\": ");
    jint(out, (long long)fstart);                                  
    jraw(out, ", \"len\": ");
    jint(out, (long long)sp->prolog_len);
    jraw(out, " },\n                 \"epilogue\": { \"start\": ");
    jint(out, (long long)(fstart + sp->epilog_off));
    jraw(out, ", \"len\": ");
    jint(out, (long long)sp->epilog_len);
    jraw(out, " } },\n      \"vars\": [");

                                                 
    int nv = sp->nvars;
    if (nv > 0 && sp->vars) {
      DebugVar **vs = (DebugVar **)malloc((size_t)nv * sizeof(DebugVar *));
      if (!vs) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
      for (int i = 0; i < nv; i++) vs[i] = &sp->vars[i];
      qsort(vs, (size_t)nv, sizeof(DebugVar *), cmp_var_ptr);
      for (int i = 0; i < nv; i++) {
        DebugVar *v = vs[i];
        jraw(out, i ? ",\n        { \"name\": " : "\n        { \"name\": ");
        jstr(out, v->name ? v->name : "?");
        jraw(out, ", \"type\": ");
        jstr(out, v->type);
        jraw(out, ", \"kind\": ");
        jstr(out, var_kind_name(v->kind));
        jraw(out, ", \"slot\": ");
        jint(out, (long long)v->slot);
        jraw(out, ", \"line\": ");
        jint(out, (long long)v->line);
        jraw(out, " }");
      }
      free(vs);
      jraw(out, "\n      ]\n    }");
    } else {
      jraw(out, "]\n    }");
    }
  }
  jraw(out, nf ? "\n  ]" : "]");
  if (full) {
    jraw(out, ",\n  \"globals\": [");
    for (int g = 0; g < gen->nglobals; g++) {
      GlobalVar *gv = &gen->globals[g];
      jraw(out, g ? ",\n    { \"name\": " : "\n    { \"name\": ");
      jstr(out, gv->name ? gv->name : "?");
      jraw(out, ", \"ty\": ");
      jint(out, (long long)gv->ty);
      jraw(out, ", \"size\": ");
      jint(out, (long long)gv->size);
      jraw(out, ", \"offset\": ");
      jint(out, (long long)gv->doff);
      jraw(out, ", \"arrLen\": ");
      jint(out, (long long)gv->arr_len);
      jraw(out, ", \"elemTy\": ");
      jint(out, (long long)gv->elem_ty);
      jraw(out, ", \"structIdx\": ");
      jint(out, (long long)gv->struct_idx);
      jraw(out, " }");
    }
    jraw(out, "\n  ]");
  }
  jraw(out, "\n}\n");
  free(fs);
}
