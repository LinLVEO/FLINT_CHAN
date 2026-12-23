                                                    
                                                                   
  
                                                      
                                                
                              
  
                                                            
                                                                          
                                                 
  
                                                       
                                                       
                                       
                                                                
                                                             
                                                                 
                                                                        
                                                                      
                                                               
                                                                                   
  
                                           
                                     
                                                            
                                   
                                  
                                       
                                                            
                                                              
  
                                  

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flint.h"
#include "stamp.h"

#define IMAGE_BASE  FLINT_IMAGE_BASE                                             
#define SEC_ALIGN   0x1000                           
#define FILE_ALIGN  0x200                         
#define TEXT_RVA    FLINT_TEXT_RVA                        
#define TEXT_RAW    FLINT_TEXT_RAW                                       
                                                                           
                                                                          
                                                                     
                                                                
                                                                 
                                                           
                                                       
#define HEADER_SIZE 0x200                                                                          
#define STR2(x) #x
#define STR(x) STR2(x)
                                                                          
                                                                   
                                                        
                                       
  
                                               
                                                                           
                                                                    
                                      
                                                                  
                                                 
                         
                                                          
                                                                  
                                                                 
                                                                                     
                                                                               
                                                  
                                                           
                                                         
                                                   
#define MAX_IMPORTS 128                                    
#define MAX_GROUPS  12                                    
                                                                       
                                                                     
#define IMPORT_DLL_NAME_MAX 63

                                                                                          
                                                           
                                                                          
                                                              
                                     
                                                           
                                                                
                                                                                   
                                           
                                                                        
                                           
                                                                     
                                                                                             
                                     
                                                           
                                                   
#define RSRC_LANG       0x409                                         
#define RSRC_MF_OFF     0x58                         
#define RSRC_SIZE_MIN   0x58                              
#define RSRC_CHAR       0x40000040                                      
                                                             
                                                                                    
                                                    
#define DBG_CHAR        0x42000040
#define STAMP_CHAR      0x40000040
#define MANIFEST_XML \
  "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n" \
  "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n" \
  "  <trustInfo xmlns=\"urn:schemas-microsoft-com:asm.v3\">\n" \
  "    <security>\n" \
  "      <requestedPrivileges>\n" \
  "        <requestedExecutionLevel level=\"requireAdministrator\" uiAccess=\"false\" />\n" \
  "      </requestedPrivileges>\n" \
  "    </security>\n" \
  "  </trustInfo>\n" \
  "</assembly>\n"

//@fn 1 8314ddefbed4a38feb97b78efda52bbd345fc9529460ee6e1a80a51eda734099 #01581
static uint32_t align_up(uint32_t v, uint32_t a) {
  return (v + a - 1) / a * a;
}

                                                                       
                                                             
//@fn 1 95c397e998d1df18887d39fd734e42ae38e90636a4d6e6a152fd8b237f43170b #01582
int pe_nsec_all(int two_sec, int has_admin, int has_debug, int has_stamp) {
  return (two_sec ? 2 : 1) + (has_admin ? 1 : 0) + 1 + (has_stamp ? 1 : 0) + (has_debug ? 3 : 0);
}
                                                                                   
                                                   
//@fn 1 b53c773d47064bbd848d520fb5d01334b226dd490313f31f1b5dafe97ce3f8f8 #01583
uint32_t pe_headers_size(int nsec_all) {
  uint32_t v = align_up(0x148 + (uint32_t)nsec_all * 40, FILE_ALIGN);
  return v < HEADER_SIZE ? HEADER_SIZE : v;
}

//@fn 1 df9db03a14d92284e758596fdeb18e324364d9b98c03724ee7ec3c1dbfa43334 #01584
static void w8(Buf *b, uint8_t x) { buf_byte(b, x); }
//@fn 1 1daeaa50b3c2350c311fb7eeb61e63d9ba9a53c60ead741ca216abca22fa9f96 #01585
static void w16(Buf *b, uint16_t x) { buf_byte(b, x & 0xFF); buf_byte(b, (x >> 8) & 0xFF); }
//@fn 1 05ffcd7f863514ab1a56fedb382b108169635bc6d2e0e6bc9cf39a64731ebbda #01586
static void w32(Buf *b, uint32_t x) { buf_u32(b, x); }
//@fn 1 b38baf74699d6ef2a4a818ecc5403578c5cadcc65ef74e7a8a4c57e8450ff73b #01587
static void w64(Buf *b, uint64_t x) { buf_u64(b, x); }
//@fn 1 046391d2ae46a00641c9c2280fc74134a7f52df8576b367b2ad98d2967bce74a #01588
static void wz(Buf *b, size_t n) { for (size_t i = 0; i < n; i++) buf_byte(b, 0); }

//@fn 1 a55daeb619a16843043a650bc0789851453fd3d5710995833436547cd1161d2e #01589
static void dos_header(Buf *b) {
  w16(b, 0x5A4D);          
  wz(b, 0x3A);
  w32(b, 0x40);              
}

//@fn 1 e1790f5f08ea4e7b1fb51b035f3eb413ca7a4486a1b1cb7786f13258b7c5550b #01590
static void coff_header(Buf *b, int nsections, uint32_t ptr_symtab, uint32_t nsyms) {
  w16(b, 0x8664);                           
  w16(b, (uint16_t)nsections);                   
  w32(b, 0);                                 
                                                                                       
                                                           
                                                                                           
                                                                                       
                                                          
  w32(b, ptr_symtab);                                                    
  w32(b, nsyms);                                                  
  w16(b, 0xF0);                                     
  w16(b, 0x0022);                              
}

//@fn 1 fd20bb231e745060d51dfa324e6c2d23adee6d416388213561a8a8ca0a8bd422 #01591
static void opt_header(Buf *b, uint32_t size_of_image, uint32_t size_of_code,
                       uint32_t size_of_init_data, uint32_t size_of_headers,
                       uint32_t import_rva, uint32_t import_size,
                       uint32_t rsrc_rva, uint32_t rsrc_size,
                       uint32_t iat_rva, uint32_t iat_size,
                       uint32_t entry_rva, uint16_t subsystem) {
  w16(b, 0x20B);                            
  w8(b, 0); w8(b, 0);                    
  w32(b, size_of_code);                                          
  w32(b, size_of_init_data);                                                       
  w32(b, 0);                                           
                                                                         
                                                                  
  w32(b, entry_rva);                                            
  w32(b, entry_rva);                      
  w64(b, IMAGE_BASE);                    
  w32(b, SEC_ALIGN);                            
  w32(b, FILE_ALIGN);                        
  w16(b, 6); w16(b, 0);                  
  w16(b, 0); w16(b, 0);                 
  w16(b, 6); w16(b, 0);                         
  w32(b, 0);                                     
  w32(b, size_of_image);                   
  w32(b, size_of_headers);                                                           
  w32(b, 0);                            
                                                                     
                                                 
                                                                 
  w16(b, subsystem);                                                    
                                                                 
                                                               
                                                                       
                                                          
  w16(b, 0x0160);                                                                                         
                                                                          
                                                              
                                                          
                                          
                                                              
                                   
  w64(b, 0x1000000);                                      
  w64(b, 0x1000);                                
  w64(b, 0x100000);                              
  w64(b, 0x1000);                               
  w32(b, 0);                               
  w32(b, 16);                                      
  for (int i = 0; i < 16; i++) {
    if (i == 1) { w32(b, import_rva); w32(b, import_size); }              
    else if (i == 2) { w32(b, rsrc_rva); w32(b, rsrc_size); }                                         
                                                                              
                                                                  
                                                              
                                                                     
                                                    
    else if (i == 12) { w32(b, iat_rva); w32(b, iat_size); }            
    else { w32(b, 0); w32(b, 0); }
  }
}

                                                
//@fn 1 9291bc4a5b5cec0136ab51392d3626e3210869da0f722770d3c3ed2acfc83302 #01592
static void section_header(Buf *b, const char *name, uint32_t virtual_size,
                           uint32_t rva, uint32_t size_of_raw, uint32_t raw_ptr,
                           uint32_t characteristics) {
  char nm[8];
  memset(nm, 0, sizeof(nm));
  size_t nl = strlen(name);
  if (nl > 8) nl = 8;
  memcpy(nm, name, nl);
  buf_bytes(b, (const uint8_t *)nm, 8);
  w32(b, virtual_size);                    
  w32(b, rva);                                
  w32(b, size_of_raw);                       
  w32(b, raw_ptr);                              
  w32(b, 0);                                                                     
  w32(b, 0);                                        
  w16(b, 0);                                       
  w16(b, 0);                                       
  w32(b, characteristics);
}

                       
                                                                               
                                                           
typedef struct {
  char dll[64];                                
  int nfuncs;                   
  int cap_names;                             
  char **names;                              
} ImpGroup;

                                            
                                                             
                                                       
                                              
                                                                   
                                           
                                                    
                                                                
                                              
//@fn 1 6844e1f5f73e21199273a299a06be134fc9be3946c188f56f274090392117d75 #01593
int pe_import_module_name_len(const char *declared) {
  int n = (int)strlen(declared);
  if (strchr(declared, '.') || strchr(declared, '\\') || strchr(declared, '/'))
    return n;                                         
  return n + 4;                               
}

                                                                        
//@fn 1 7ab392b87fd69c63ae5f3e29302139b9527d4a0af660c57e78394ec8c6aeb73c #01594
void pe_import_module_name(const char *declared, char *out, size_t cap) {
  if (strchr(declared, '.') || strchr(declared, '\\') || strchr(declared, '/'))
    snprintf(out, cap, "%s", declared);
  else
    snprintf(out, cap, "%s.dll", declared);
}

                                                  
                                                
//@fn 1 abc2a8d9b2ff3c42d6c7c9c459492a29e34f098f8ee8b84f09272b21c8c170d5 #01595
static int group_add(ImpGroup *g, const char *name) {
  if (g->nfuncs == g->cap_names) {
    int nc = g->cap_names ? g->cap_names * 2 : 8;
    char **nn = realloc(g->names, (size_t)nc * sizeof(char *));
    if (!nn) return -1;
    g->names = nn;
    g->cap_names = nc;
  }
  g->names[g->nfuncs] = strdup(name);
  if (!g->names[g->nfuncs]) return -1;
  g->nfuncs++;
  return 0;
}

                                        
                                                                   
                                                              
//@fn 1 3ff6d9342a08e9a94dd2254c2ce09f8f03ccd8455804a57cb443a50051beabaf #01596
static void rsrc_write(Buf *b, uint32_t rsrc_rva) {
  const uint32_t mlen = (uint32_t)strlen(MANIFEST_XML);

                                  
  w32(b, 0); w32(b, 0); w16(b, 0); w16(b, 0); w16(b, 0); w16(b, 1);
                                                 
  w32(b, 24); w32(b, 0x80000000u | 0x18u);
               
  w32(b, 0); w32(b, 0); w16(b, 0); w16(b, 0); w16(b, 0); w16(b, 1);
                                                                      
  w32(b, 1); w32(b, 0x80000000u | 0x30u);
               
  w32(b, 0); w32(b, 0); w16(b, 0); w16(b, 0); w16(b, 0); w16(b, 1);
                                                    
  w32(b, RSRC_LANG); w32(b, 0x48u);
                           
  w32(b, rsrc_rva + RSRC_MF_OFF); w32(b, mlen); w32(b, 0); w32(b, 0);
               
  buf_bytes(b, (const uint8_t *)MANIFEST_XML, mlen);
}

                                
                                                    
                                                                 
                                                         
typedef struct {
  ImpGroup *groups;
  int ngroups;
  int total;
  int *api_slot;                                  
  int *api_group;                       
  int *api_pos;                       
} ImportTable;

//@fn 1 fe9dc555088a26edad4e73f56bd16f4de43f1089fe54b68ba0da14cf6ef14fab #01597
static int pe_collect_imports(GenResult *gen, ImportTable *it, char **err) {
                                                            
                                                                       
  int cap_groups = MAX_GROUPS;                                
  ImpGroup *groups = calloc((size_t)cap_groups, sizeof(ImpGroup));
  int *api_slot = malloc((size_t)(gen->napis + 1) * sizeof(int));
  int *api_group = malloc((size_t)(gen->napis + 1) * sizeof(int));
  int *api_pos = malloc((size_t)(gen->napis + 1) * sizeof(int));
  if (!groups || !api_slot || !api_group || !api_pos) {
    if (err) *err = "内存不足（导入表）";
    return -1;
  }
  int ngroups = 0;
  int total = 0;

  snprintf(groups[0].dll, sizeof(groups[0].dll), "kernel32.dll");
  if (group_add(&groups[0], "ExitProcess") != 0) { if (err) *err = "内存不足（导入名表）"; return -1; }
  ngroups = 1;
  total = 1;                                       

  for (int i = 0; i < gen->napis; i++) {
    ApiDef *a = &gen->apis[i];
    char fn[64];
                                                                    
                                                                      
    pe_import_module_name(a->dll, fn, sizeof(fn));
    int gi = -1;
    for (int g = 0; g < ngroups; g++)
      if (strcmp(groups[g].dll, fn) == 0) { gi = g; break; }
    if (gi < 0) {
      if (ngroups == cap_groups) {                                       
        int nc = cap_groups * 2;
        ImpGroup *ng = realloc(groups, (size_t)nc * sizeof(ImpGroup));
        if (!ng) { if (err) *err = "内存不足（导入模块表）"; return -1; }
        memset(ng + cap_groups, 0, (size_t)(nc - cap_groups) * sizeof(ImpGroup));
        groups = ng;
        cap_groups = nc;
      }
      gi = ngroups;
      snprintf(groups[gi].dll, sizeof(groups[gi].dll), "%s", fn);
      ngroups++;
    }
    ImpGroup *g = &groups[gi];
    api_group[i] = gi;
    api_pos[i] = g->nfuncs;                                    
                    
    if (group_add(g, a->import_name ? a->import_name : a->name) != 0) {
      if (err) *err = "内存不足（导入名表）";
      return -1;
    }
    total++;
  }

                                                              
                                                             
                                                       
                                                                 
                                                                   
  {
    int *base_slot = malloc((size_t)ngroups * sizeof(int));
    if (!base_slot) { if (err) *err = "内存不足（导入槽表）"; return -1; }
    base_slot[0] = 0;
    for (int g = 1; g < ngroups; g++)
      base_slot[g] = base_slot[g - 1] + groups[g - 1].nfuncs;
    for (int i = 0; i < gen->napis; i++)
      api_slot[i] = base_slot[api_group[i]] + api_pos[i];
    free(base_slot);
  }

  it->groups = groups;
  it->ngroups = ngroups;
  it->total = total;
  it->api_slot = api_slot;
  it->api_group = api_group;
  it->api_pos = api_pos;
  return 0;
}

                    
                                                               
                                                                          
                                                                 
                                                                              
                                                                 
                                                      
//@fn 1 737cdd002722b2ffb3aa226554c20e4ad6aae5f2603ad08e9de4aadc31f5589e #01598
static void pe_patch_sites(GenResult *gen, const int *api_slot, const uint32_t *iat_slot_rva, uint32_t data_rva) {
  {
    uint32_t d = iat_slot_rva[0] - (TEXT_RVA + (uint32_t)gen->disp_off + 4);
    buf_patch_u32(&gen->code, gen->disp_off, d);
  }
  for (size_t i = 0; i < gen->napi_sites; i++) {
    int slot = api_slot[gen->api_sites[i].api];
    uint32_t d = iat_slot_rva[slot] - (TEXT_RVA + (uint32_t)gen->api_sites[i].off + 4);
    buf_patch_u32(&gen->code, gen->api_sites[i].off, d);
  }
  for (size_t i = 0; i < gen->nguses; i++) {
    GUse *u = &gen->guses[i];
    int64_t tgt = (int64_t)data_rva + gen->globals[u->gi].doff;
    int64_t insn_end = (int64_t)TEXT_RVA + (int64_t)u->off + 4;
    buf_patch_u32(&gen->code, u->off, (uint32_t)(tgt - insn_end));
  }
}

                                              
                                                  
typedef struct {
  int nsec_all, has_debug, has_admin, two_sec, want_gui, has_stamp;
  uint32_t strtab_off, size_of_image;
  uint32_t text_raw_size, data_raw_size, rsrc_raw_size;
  uint32_t stamp_rva, stamp_vs, stamp_rs, stamp_raw;
  uint32_t hdr_size, desc_rva, desc_bytes;
  uint32_t rsrc_rva, rsrc_vsize, rsrc_raw_ptr;
  uint32_t idata_rva, idata_vsize, idata_raw_size, idata_raw_ptr;
  uint32_t entry_rva, text_vsize, text_sec_va;
  uint32_t data_rva, data_vsize, data_raw_ptr;
  uint32_t dbg_line_vs, dbg_info_vs, dbg_abbrev_vs;
  uint32_t dbg_line_rva, dbg_info_rva, dbg_abbrev_rva;
  uint32_t dbg_line_rs, dbg_info_rs, dbg_abbrev_rs;
  uint32_t dbg_line_raw, dbg_info_raw, dbg_abbrev_raw;
  uint32_t name_off_line, name_off_info, name_off_abbrev;
  uint32_t text_char, data_char, idata_char;
} PeHdrPack;

//@fn 1 6ae56f4f97a3f761940f28fba7a910cb308078afaeeee95debd6afef9a63d007 #01599
static void pe_write_headers(Buf *out, const PeHdrPack *h) {
  dos_header(out);
  buf_bytes(out, (const uint8_t *)"PE\0\0", 4);
  coff_header(out, h->nsec_all, h->has_debug ? h->strtab_off : 0, 0);
  opt_header(out, h->size_of_image, h->text_raw_size,
             h->data_raw_size + h->rsrc_raw_size + (h->has_stamp ? h->stamp_rs : 0) +
                 (h->has_debug ? (h->dbg_line_rs + h->dbg_info_rs + h->dbg_abbrev_rs) : 0),
             h->hdr_size,
             h->desc_rva, h->desc_bytes, h->rsrc_rva, h->rsrc_vsize, h->idata_rva, h->idata_vsize, h->entry_rva,
             (uint16_t)(h->want_gui ? 2 : 3));                                      
  section_header(out, ".text", h->text_vsize, h->text_sec_va, h->text_raw_size, h->hdr_size,
                 h->text_char);                       
  if (h->two_sec)
    section_header(out, ".data", h->data_vsize, h->data_rva, h->data_raw_size, h->data_raw_ptr,
                   h->data_char);                               
  if (h->has_admin)
    section_header(out, ".rsrc", h->rsrc_vsize, h->rsrc_rva, h->rsrc_raw_size, h->rsrc_raw_ptr,
                   RSRC_CHAR);                                          
                                                              
  section_header(out, ".idata", h->idata_vsize, h->idata_rva, h->idata_raw_size, h->idata_raw_ptr,
                 h->idata_char);                               
  if (h->has_stamp)
    section_header(out, ".flcstmp", h->stamp_vs, h->stamp_rva, h->stamp_rs, h->stamp_raw,
                   STAMP_CHAR);
  if (h->has_debug) {
                                                        
    char n1[16], n2[16], n3[16];
    snprintf(n1, sizeof(n1), "/%u", (unsigned)h->name_off_line);
    snprintf(n2, sizeof(n2), "/%u", (unsigned)h->name_off_info);
    snprintf(n3, sizeof(n3), "/%u", (unsigned)h->name_off_abbrev);
    section_header(out, n1, h->dbg_line_vs, h->dbg_line_rva, h->dbg_line_rs, h->dbg_line_raw, DBG_CHAR);
    section_header(out, n2, h->dbg_info_vs, h->dbg_info_rva, h->dbg_info_rs, h->dbg_info_raw, DBG_CHAR);
    section_header(out, n3, h->dbg_abbrev_vs, h->dbg_abbrev_rva, h->dbg_abbrev_rs, h->dbg_abbrev_raw, DBG_CHAR);
  }
}

                                        
                                                                  
                                       
typedef struct {
  int two_sec, has_admin, has_debug, has_stamp, ngroups;
  ImpGroup *groups;
  uint32_t code_len, desc_rva, hdr_size, text_raw_size;
  uint32_t data_raw_ptr, data_vsize, data_raw_size;
  uint32_t rsrc_raw_ptr, rsrc_raw_size, rsrc_rva;
  uint32_t idata_raw_ptr, idata_raw_size;
  uint32_t stamp_raw, stamp_rs;
  const unsigned char *stamp_data;
  size_t stamp_len;
  uint32_t *mod_int_rva, *mod_dll_rva, *mod_iat_rva;
  uint32_t **hint_item_rva;
  uint32_t dbg_line_raw, dbg_info_raw, dbg_abbrev_raw;
  uint32_t dbg_line_rs, dbg_info_rs, dbg_abbrev_rs;
  uint32_t strtab_off, strtab_size;
  Buf dbg_line, dbg_info, dbg_abbrev;
} PeBodyPack;

//@fn 1 0a53ef2200be99a1409bd8af72dc9b24a518591476cd2d10785e7c6da47da055 #01600
static void pe_write_sections(Buf *out, const PeBodyPack *b, GenResult *gen) {
                                 
  buf_bytes(out, gen->code.data, b->code_len);
  while (out->len < b->hdr_size + (b->desc_rva - TEXT_RVA)) buf_byte(out, 0);

                                   
  for (int g = 0; g < b->ngroups; g++) {
    w32(out, b->mod_int_rva[g]);                             
    w32(out, 0);                                   
    w32(out, 0);                                    
    w32(out, b->mod_dll_rva[g]);          
    w32(out, b->mod_iat_rva[g]);                     
  }
  wz(out, 20);                             

                                                                
  for (int g = 0; g < b->ngroups; g++) {
    ImpGroup *grp = &b->groups[g];
    for (int f = 0; f < grp->nfuncs; f++)
      w64(out, (uint64_t)b->hint_item_rva[g][f]);
    w64(out, 0);
    for (int f = 0; f < grp->nfuncs; f++) {
      w16(out, 0);                     
      buf_bytes(out, (const uint8_t *)grp->names[f], strlen(grp->names[f]));
      buf_byte(out, 0);
    }
    buf_bytes(out, (const uint8_t *)grp->dll, strlen(grp->dll));
    buf_byte(out, 0);
  }

                                      
  while (out->len < b->hdr_size + b->text_raw_size) buf_byte(out, 0);

                                                 
  if (b->two_sec) {
    while (out->len < b->data_raw_ptr) buf_byte(out, 0);
    for (uint32_t i = 0; i < b->data_vsize; i++) buf_byte(out, 0);
    for (int i = 0; i < gen->nglobals; i++) {
      GlobalVar *g = &gen->globals[i];
                                                                            
                                                                        
      if (g->init_len <= 0 || !g->init) continue;
      size_t at = b->data_raw_ptr + (size_t)g->doff;
      for (int k = 0; k < g->init_len; k++)
        out->data[at + (size_t)k] = g->init[k];
    }
    while (out->len < b->data_raw_ptr + b->data_raw_size) buf_byte(out, 0);
  }

                                 
  if (b->has_admin) {
    while (out->len < b->rsrc_raw_ptr) buf_byte(out, 0);
    rsrc_write(out, b->rsrc_rva);
    while (out->len < b->rsrc_raw_ptr + b->rsrc_raw_size) buf_byte(out, 0);
  }

                                                  
  {
    while (out->len < b->idata_raw_ptr) buf_byte(out, 0);
    for (int g = 0; g < b->ngroups; g++) {
      ImpGroup *grp = &b->groups[g];
      for (int f = 0; f < grp->nfuncs; f++)
        w64(out, (uint64_t)b->hint_item_rva[g][f]);
      w64(out, 0);
    }
    while (out->len < b->idata_raw_ptr + b->idata_raw_size) buf_byte(out, 0);
  }

  if (b->has_stamp) {
    while (out->len < b->stamp_raw) buf_byte(out, 0);
    if (b->stamp_len) buf_bytes(out, b->stamp_data, b->stamp_len);
    while (out->len < b->stamp_raw + b->stamp_rs) buf_byte(out, 0);
  }

                                
  if (b->has_debug) {
    while (out->len < b->dbg_line_raw) buf_byte(out, 0);
    buf_bytes(out, b->dbg_line.data, b->dbg_line.len);
    while (out->len < b->dbg_line_raw + b->dbg_line_rs) buf_byte(out, 0);
    while (out->len < b->dbg_info_raw) buf_byte(out, 0);
    buf_bytes(out, b->dbg_info.data, b->dbg_info.len);
    while (out->len < b->dbg_info_raw + b->dbg_info_rs) buf_byte(out, 0);
    while (out->len < b->dbg_abbrev_raw) buf_byte(out, 0);
    buf_bytes(out, b->dbg_abbrev.data, b->dbg_abbrev.len);
    while (out->len < b->dbg_abbrev_raw + b->dbg_abbrev_rs) buf_byte(out, 0);
    while (out->len < b->strtab_off) buf_byte(out, 0);
    w32(out, b->strtab_size);
    buf_bytes(out, (const uint8_t *)".debug_line", strlen(".debug_line"));   buf_byte(out, 0);
    buf_bytes(out, (const uint8_t *)".debug_info", strlen(".debug_info"));   buf_byte(out, 0);
    buf_bytes(out, (const uint8_t *)".debug_abbrev", strlen(".debug_abbrev")); buf_byte(out, 0);
  }
}

                                               
                                            
                                            
typedef struct {
  int has_admin, has_debug, has_stamp, napis, total, ngroups;
  ImpGroup *groups;
  uint32_t stamp_rva, stamp_vs;
  uint32_t data_rva, text_vsize, rsrc_rva, data_vsize, rsrc_vsize;
  uint32_t data_raw_ptr, text_file_end, code_len, desc_rva, desc_bytes;
  uint32_t *mod_dll_rva, *mod_iat_rva;
  uint32_t **hint_item_rva;
  uint32_t *iat_slot_rva;
  int *api_slot, *api_group;
  uint32_t entry_rva, text_sec_va, text_sec_char, size_of_image;
  uint32_t idata_rva, idata_vsize, prev_loaded_vend, loaded_file_end;
  uint32_t dbg_line_rva, dbg_line_vs, dbg_info_rva, dbg_info_vs, dbg_abbrev_rva, dbg_abbrev_vs;
  uint32_t dbg_line_raw, name_off_line, name_off_info, name_off_abbrev, strtab_size;
} PeCheck;

//@fn 1 76d6160f010356aafa349a46a7b83f9cb5e2227b4c269b5bdc01c47db121aa18 #01601
static int pe_check_layout(const PeCheck *c, char **err) {
                                                            
                                                                     
                                                        
                                                                 
                          
                                               
                                                            
  {
                                                    
                                                                            
                                                                                                    
                                                                                                   
                                                                       
                                                   
    if (c->data_rva != align_up(TEXT_RVA + c->text_vsize, SEC_ALIGN)) {
      if (err) *err = "内部布局违规(I2)：.data 与 .text 之间出现额外虚拟地址空隙（Windows 会拒载）——请检查 data_rva 算式";
      return -1;
    }
                                                                    
                                                                     
    if (c->has_admin) {
      if (c->rsrc_rva != align_up(c->data_rva + c->data_vsize, SEC_ALIGN)) {
        if (err) *err = "内部布局违规(I11)：.rsrc 与前一节之间出现额外虚拟地址空隙（Windows 会拒载）——请检查 rsrc_rva 算式";
        return -1;
      }
                                                        
                                                     
                                                 
      const uint32_t mlen = (uint32_t)strlen(MANIFEST_XML);
      const uint32_t de_end = 0x48 + 16;                                               
      if (de_end != RSRC_MF_OFF || c->rsrc_rva + RSRC_MF_OFF + mlen > c->rsrc_rva + c->rsrc_vsize) {
        if (err) *err = "内部布局违规(I10)：资源数据项/清单正文越出 .rsrc 节（系统读不到清单→双击不提权且不报错）——请检查 RSRC_* 偏移与 rsrc_vsize 算式";
        return -1;
      }
    }
                                                               
                                                                       
                                                    
    if (c->data_raw_ptr != align_up(c->text_file_end, FILE_ALIGN)) {
      if (err) *err = "内部布局违规(I3)：.data 文件偏移不落在 .text 末尾之后（节文件区间重叠，会静默覆盖代码）——请检查 data_raw_ptr 算式";
      return -1;
    }
                                                   
                                                     
                                                            
                                                                          
    uint32_t need = TEXT_RVA + c->code_len;
    if (c->desc_rva + c->desc_bytes > need) need = c->desc_rva + c->desc_bytes;
    for (int g = 0; g < c->ngroups; g++) {
      uint32_t dll_end = c->mod_dll_rva[g] + (uint32_t)strlen(c->groups[g].dll) + 1;
      if (dll_end > need) need = dll_end;
      for (int f = 0; f < c->groups[g].nfuncs; f++) {
        uint32_t hn_end = c->hint_item_rva[g][f] + 2 + (uint32_t)strlen(c->groups[g].names[f]) + 1;
        if (hn_end > need) need = hn_end;
      }
    }
                                                                                   
                                                         
    if (TEXT_RVA + c->text_vsize < need) {
      if (err) *err = "内部布局违规(I4)：.text 的 VirtualSize 装不下节内结构（代码/导入描述符/导入表）——请检查 text_vsize 算式";
      return -1;
    }
                                        
                                                              
                                         
    for (int i = 0; i < c->napis; i++) {
      uint32_t s = c->iat_slot_rva[c->api_slot[i]];
      uint32_t gbeg = c->mod_iat_rva[c->api_group[i]];
      uint32_t gend = gbeg + (uint32_t)c->groups[c->api_group[i]].nfuncs * 8;
      if (s < gbeg || s >= gend) {
        if (err) *err = "内部布局违规(I6)：导入槽序与声明模块组不同构（调用点会指向别的 IAT 槽、静默调错函数）——请检查 api_slot 算式";
        return -1;
      }
    }
                                           
                                                                                       
                                                                 
    {
      int in_range = (c->entry_rva >= c->text_sec_va) &&
                     ((uint64_t)c->entry_rva + 16 <= (uint64_t)c->text_sec_va + (uint64_t)c->text_vsize);
      int exec_ok  = (c->text_sec_char & 0x20000000u) != 0;                            
      if (!in_range || !exec_ok) {
        if (err) *err = "内部布局违规(I7)：入口点不在可执行的第一节虚拟区间内——请检查节序与入口点算式";
        return -1;
      }
    }
                                                
                                                                                             
                                                                                                        
                                                                                  
                                                        
                                                                 
                                                                          
                                                                              
                                                                                      
                                               
    if (c->size_of_image != align_up(c->size_of_image, SEC_ALIGN)) {
      if (err) *err = "内部布局违规(I9)：SizeOfImage 不是 SectionAlignment 的整数倍（违反 PE 规范 must，且让 I1 漏扫页尾）——请检查 size_of_image 是否漏了 align_up";
      return -1;
    }
                                                                                
                                                  
    if (c->has_debug) {
                                               
      uint32_t prev_end_rva = c->has_stamp ? (c->stamp_rva + c->stamp_vs)
                                           : (c->idata_rva + c->idata_vsize);
      if (c->dbg_line_rva != align_up(prev_end_rva, SEC_ALIGN) ||
          c->dbg_info_rva != align_up(c->dbg_line_rva + c->dbg_line_vs, SEC_ALIGN) ||
          c->dbg_abbrev_rva != align_up(c->dbg_info_rva + c->dbg_info_vs, SEC_ALIGN)) {
        if (err) *err = "内部布局违规(I12)：调试节之间出现额外虚拟地址空隙（规范要求节 VA 升序且紧邻）——请检查 dbg_*_rva 算式";
        return -1;
      }
                                                       
                                    
      if (c->dbg_line_raw != align_up(c->loaded_file_end, FILE_ALIGN) || (DBG_CHAR & 0x20000000u) != 0) {
        if (err) *err = "内部布局违规(I1/扫描域)：被 I1 排除的字节不正好是（不可执行的）调试节 —— 会漏扫绝对地址，请检查 dbg_line_raw 算式";
        return -1;
      }
                                                                 
                                                                                          
      if (c->name_off_line != 4 ||
          c->name_off_info != c->name_off_line + (uint32_t)strlen(".debug_line") + 1 ||
          c->name_off_abbrev != c->name_off_info + (uint32_t)strlen(".debug_info") + 1 ||
          c->strtab_size != c->name_off_abbrev + (uint32_t)strlen(".debug_abbrev") + 1) {
        if (err) *err = "内部布局违规(I13)：COFF 字符串表偏移与节名不匹配（工具会读不出节名 → 整个文件不可识别）——请检查 name_off_*/strtab_size 算式";
        return -1;
      }
    }
  }

                                                                 
                                                          
                                                        
  {
                                                          
                                                              
    if (c->idata_rva / SEC_ALIGN <= (TEXT_RVA + c->text_vsize - 1) / SEC_ALIGN) {
      if (err) *err = "内部布局违规(I16)：.idata 与 .text 落在同一页（loader 写 IAT 会连带放开代码页）——请检查 idata_rva 算式";
      return -1;
    }
                                                                    
    if (c->idata_rva != align_up(c->prev_loaded_vend, SEC_ALIGN)) {
      if (err) *err = "内部布局违规(I16)：.idata 与前一节之间出现额外虚拟地址空隙（Windows 会拒载）——请检查 idata_rva 算式";
      return -1;
    }
    if (c->has_stamp && c->stamp_rva != align_up(c->idata_rva + c->idata_vsize, SEC_ALIGN)) {
      if (err) *err = "内部布局违规(I22)：.flcstmp 与 .idata 之间出现额外虚拟地址空隙（Windows 会拒载）——请检查 stamp_rva 算式";
      return -1;
    }
                                                                 
    for (int k = 0; k < c->total; k++) {
      uint32_t sl = c->iat_slot_rva[k];
      if (sl < c->idata_rva || sl + 8 > c->idata_rva + c->idata_vsize) {
        if (err) *err = "内部布局违规(I17)：IAT 槽没有落在 .idata 区间内（防半挪状态）——请检查 mod_iat_rva 算式";
        return -1;
      }
      if (sl >= TEXT_RVA && sl < TEXT_RVA + c->text_vsize) {
        if (err) *err = "内部布局违规(I17)：.text 区间内仍有 IAT 槽（代码页会被 loader 临时放开）——请检查布局";
        return -1;
      }
    }
                                                             
                                                               
  }

  return 0;
}

//@fn 1 81b9b9efe5940b566da4d239d24c537374613e56cfc52feb51fa49154ecd8717 #01602
int pe_build(GenResult *gen, Buf *out, char **err) {
  buf_init(out);
  if (err) *err = NULL;

  const uint32_t code_len = (uint32_t)gen->code.len;

                                                                 
  ImportTable it;
  if (pe_collect_imports(gen, &it, err) != 0) return -1;
  ImpGroup *groups = it.groups;
  int ngroups = it.ngroups;
  int total = it.total;
  int *api_slot = it.api_slot;
  int *api_group = it.api_group;

                                 
                                                              
  uint32_t *mod_int_rva = calloc((size_t)ngroups, sizeof(uint32_t));
  uint32_t *mod_iat_rva = calloc((size_t)ngroups, sizeof(uint32_t));
  uint32_t *mod_dll_rva = calloc((size_t)ngroups, sizeof(uint32_t));                  
  uint32_t **hint_item_rva = calloc((size_t)ngroups, sizeof(uint32_t *));                             
  uint32_t *iat_slot_rva = calloc((size_t)(total ? total : 1), sizeof(uint32_t));                    
  if (!mod_int_rva || !mod_iat_rva || !mod_dll_rva || !hint_item_rva || !iat_slot_rva) {
    if (err) *err = "内存不足（导入布局表）";
    return -1;
  }
  uint32_t cursor = align_up(TEXT_RVA + code_len, 8);
  uint32_t desc_rva = cursor;
  uint32_t desc_bytes = (uint32_t)(ngroups + 1) * 20;
  cursor += desc_bytes;

                                                                                  
                                                                                
  for (int g = 0; g < ngroups; g++) {
    ImpGroup *grp = &groups[g];
    mod_int_rva[g] = cursor;
    cursor += (uint32_t)(grp->nfuncs + 1) * 8;
    hint_item_rva[g] = malloc((size_t)(grp->nfuncs ? grp->nfuncs : 1) * sizeof(uint32_t));
    if (!hint_item_rva[g]) { if (err) *err = "内存不足（导入提示名表）"; return -1; }
    for (int f = 0; f < grp->nfuncs; f++) {
      hint_item_rva[g][f] = cursor;
      cursor += 2 + (uint32_t)strlen(grp->names[f]) + 1;
    }
    mod_dll_rva[g] = cursor;
    cursor += (uint32_t)strlen(grp->dll) + 1;
  }
  uint32_t text_end = cursor;
                                                                 
                                                                      
                                                 
                                                    
                                                        
                                                   
  uint32_t text_vsize = align_up(text_end - TEXT_RVA, 8);
  uint32_t text_raw_size = align_up(text_vsize, FILE_ALIGN);

                                                                                   
                                                     
  if (text_vsize > FLINT_MAX_TEXT) {
    if (err) *err = "代码段超过 16 MiB 上限（FLINT_MAX_TEXT）——请精简代码";
    return -1;
  }

                                                 
                                                                        
                                                   
                                                     
                                                                          
                                                                    
                                                   
  const int HAS_STAMP = gen->want_stamp != 0;
  const int nsec_pre = pe_nsec_all(gen->data_size > 0 ? 1 : 0, gen->want_admin != 0,
                                   gen->want_debug != 0, HAS_STAMP);
  const uint32_t hdr_size = pe_headers_size(nsec_pre);
  const uint32_t text_file_end = hdr_size + text_raw_size;                      
  const uint32_t data_raw_ptr = align_up(text_file_end, FILE_ALIGN);                              
  const uint32_t data_rva = TEXT_RVA + align_up(text_vsize, SEC_ALIGN);
  gen->data_rva = data_rva;
  const uint32_t data_vsize = (uint32_t)gen->data_size;                                  
  const uint32_t data_raw_size = data_vsize ? align_up(data_vsize, FILE_ALIGN) : 0;
  const int TWO_SEC = data_vsize > 0;                             

                                                              
                                                                  
                                                                          
                                                          
  const int HAS_ADMIN = gen->want_admin != 0;
  const uint32_t rsrc_vsize    = HAS_ADMIN ? align_up(RSRC_SIZE_MIN + (uint32_t)strlen(MANIFEST_XML), 8) : 0;
  const uint32_t rsrc_raw_size = HAS_ADMIN ? align_up(rsrc_vsize, FILE_ALIGN) : 0;
  const uint32_t rsrc_rva      = HAS_ADMIN ? (data_rva + align_up(data_vsize, SEC_ALIGN)) : 0;
  const uint32_t rsrc_raw_ptr  = HAS_ADMIN ? align_up(data_raw_ptr + data_raw_size, FILE_ALIGN) : 0;
  const int NSEC = (TWO_SEC ? 2 : 1) + (HAS_ADMIN ? 1 : 0);

                                                       
                                                         
                                                                   
                                                                 
                                                                
                                                                      
  const int HAS_DEBUG = gen->want_debug != 0;

                                               
                                                                 
                                                                            
                                                      
                                                       
  const uint32_t text_file_end_all = hdr_size + text_raw_size;
  const uint32_t data_file_end     = TWO_SEC   ? (data_raw_ptr + data_raw_size)   : 0;
  const uint32_t rsrc_file_end     = HAS_ADMIN ? (rsrc_raw_ptr + rsrc_raw_size)   : 0;
  uint32_t loaded_file_end = text_file_end_all;
  if (data_file_end > loaded_file_end) loaded_file_end = data_file_end;
  if (rsrc_file_end > loaded_file_end) loaded_file_end = rsrc_file_end;

                                                                    
                                                                             
                                                                       
                                                    
                                                                       
                                                                        
                                                                    
                                                                            
  const uint32_t prev_loaded_vend = HAS_ADMIN ? (rsrc_rva + rsrc_vsize)
                                  : (TWO_SEC ? (data_rva + data_vsize) : (TEXT_RVA + text_vsize));
  const uint32_t idata_rva = align_up(prev_loaded_vend, SEC_ALIGN);
  uint32_t idata_end_rva = idata_rva;
  {
    int sc = 0;
    uint32_t ic = idata_rva;
    for (int g = 0; g < ngroups; g++) {
      ImpGroup *grp = &groups[g];
      mod_iat_rva[g] = ic;
      ic += (uint32_t)(grp->nfuncs + 1) * 8;
      for (int f = 0; f < grp->nfuncs; f++)
        iat_slot_rva[sc++] = mod_iat_rva[g] + (uint32_t)f * 8;
    }
    idata_end_rva = ic;
  }
  const uint32_t idata_vsize    = align_up(idata_end_rva - idata_rva, 8);
  const uint32_t idata_raw_size = align_up(idata_vsize, FILE_ALIGN);
  const uint32_t idata_raw_ptr  = align_up(loaded_file_end, FILE_ALIGN);
                                                             
  if (idata_raw_ptr + idata_raw_size > loaded_file_end) loaded_file_end = idata_raw_ptr + idata_raw_size;

  const unsigned char *stamp_data = NULL;
  size_t stamp_len = 0;
  uint32_t stamp_rva = 0, stamp_vs = 0, stamp_rs = 0, stamp_raw = 0;
  if (HAS_STAMP) {
    stamp_data = stamp_blob(&stamp_len);
    if (!stamp_data || stamp_len == 0) {
      if (err) *err = "版本戳数据生成失败";
      return -1;
    }
    stamp_vs = align_up((uint32_t)stamp_len, 8);
    stamp_rs = align_up(stamp_vs, FILE_ALIGN);
    stamp_rva = align_up(idata_rva + idata_vsize, SEC_ALIGN);
    stamp_raw = align_up(loaded_file_end, FILE_ALIGN);
    if (stamp_raw + stamp_rs > loaded_file_end) loaded_file_end = stamp_raw + stamp_rs;
  }

                                                     
                                                              
                                  
                                                                  
                                                             
                                                             
                                                          
                                                                            
  Buf dbg_line, dbg_info, dbg_abbrev;
  uint32_t dbg_line_rva = 0, dbg_info_rva = 0, dbg_abbrev_rva = 0;
  uint32_t dbg_line_raw = 0, dbg_info_raw = 0, dbg_abbrev_raw = 0;
  uint32_t dbg_line_vs = 0, dbg_info_vs = 0, dbg_abbrev_vs = 0;
  uint32_t dbg_line_rs = 0, dbg_info_rs = 0, dbg_abbrev_rs = 0;
  uint32_t strtab_off = 0, strtab_size = 0;
  uint32_t name_off_line = 0, name_off_info = 0, name_off_abbrev = 0;
  if (HAS_DEBUG) {
    debug_build_abbrev(&dbg_abbrev);
    debug_build_line(gen, TEXT_RVA, &dbg_line);
    debug_build_info(gen, TEXT_RVA, 0, &dbg_info);
    dbg_line_vs   = (uint32_t)dbg_line.len;
    dbg_info_vs   = (uint32_t)dbg_info.len;
    dbg_abbrev_vs = (uint32_t)dbg_abbrev.len;
    dbg_line_rs   = align_up(dbg_line_vs, FILE_ALIGN);
    dbg_info_rs   = align_up(dbg_info_vs, FILE_ALIGN);
    dbg_abbrev_rs = align_up(dbg_abbrev_vs, FILE_ALIGN);
                                      
                                                                       
    uint32_t prev_rva = HAS_STAMP ? (stamp_rva + stamp_vs) : (idata_rva + idata_vsize);
    dbg_line_rva   = align_up(prev_rva, SEC_ALIGN);
    dbg_info_rva   = align_up(dbg_line_rva + dbg_line_vs, SEC_ALIGN);
    dbg_abbrev_rva = align_up(dbg_info_rva + dbg_info_vs, SEC_ALIGN);
                                
    dbg_line_raw   = align_up(loaded_file_end, FILE_ALIGN);
    dbg_info_raw   = dbg_line_raw + dbg_line_rs;
    dbg_abbrev_raw = dbg_info_raw + dbg_info_rs;
    strtab_off     = dbg_abbrev_raw + dbg_abbrev_rs;
                                         
    const char *nm_line = ".debug_line", *nm_info = ".debug_info", *nm_abbrev = ".debug_abbrev";
    name_off_line   = 4;
    name_off_info   = name_off_line   + (uint32_t)strlen(nm_line) + 1;
    name_off_abbrev = name_off_info   + (uint32_t)strlen(nm_info) + 1;
    strtab_size     = name_off_abbrev + (uint32_t)strlen(nm_abbrev) + 1;
  }

                                                                                                  
                                                                      
                                                                            
                                                                                    
                                                           
                                                              
                                                     
  uint32_t size_of_image = data_vsize ? (data_rva + data_vsize) : (TEXT_RVA + text_vsize);
  if (HAS_ADMIN && rsrc_rva + rsrc_vsize > size_of_image) size_of_image = rsrc_rva + rsrc_vsize;
                                              
  if (idata_rva + idata_vsize > size_of_image) size_of_image = idata_rva + idata_vsize;
  if (HAS_STAMP && stamp_rva + stamp_vs > size_of_image) size_of_image = stamp_rva + stamp_vs;
                                                                         
  if (HAS_DEBUG && dbg_abbrev_rva + dbg_abbrev_vs > size_of_image)
    size_of_image = dbg_abbrev_rva + dbg_abbrev_vs;
  size_of_image = align_up(size_of_image, SEC_ALIGN);

                                                             
                                                           
  const int NSEC_ALL = NSEC + 1 + (HAS_STAMP ? 1 : 0) + (HAS_DEBUG ? 3 : 0);

                                               
  const uint32_t entry_rva     = TEXT_RVA;                                                      
  const uint32_t text_sec_va   = TEXT_RVA;                                   
  const uint32_t TEXT_SEC_CHAR = 0x60000020;                                                    
  const uint32_t DATA_SEC_CHAR = 0xC0000040;                                                          
                                                                               
                                                      
  const uint32_t IDATA_SEC_CHAR = 0x40000040;

                                                                             
                                                                                            
                                                                     
                                                                    
                                                                                                
                                                                                      
                                                             
                            
                                                                 
                                                            
                                                     
                                                                    
                                                                
                                                                    
                                                        

                                               
  PeCheck ck = {
      .has_admin = HAS_ADMIN, .has_debug = HAS_DEBUG, .has_stamp = HAS_STAMP,
      .stamp_rva = stamp_rva, .stamp_vs = stamp_vs,
      .napis = gen->napis, .total = total, .ngroups = ngroups,
      .groups = groups, .mod_dll_rva = mod_dll_rva, .mod_iat_rva = mod_iat_rva, .hint_item_rva = hint_item_rva,
      .iat_slot_rva = iat_slot_rva, .api_slot = api_slot, .api_group = api_group,
      .data_rva = data_rva, .text_vsize = text_vsize, .rsrc_rva = rsrc_rva,
      .data_vsize = data_vsize, .rsrc_vsize = rsrc_vsize, .data_raw_ptr = data_raw_ptr,
      .text_file_end = text_file_end, .code_len = code_len, .desc_rva = desc_rva, .desc_bytes = desc_bytes,
      .entry_rva = entry_rva, .text_sec_va = text_sec_va, .text_sec_char = TEXT_SEC_CHAR,
      .size_of_image = size_of_image, .idata_rva = idata_rva, .idata_vsize = idata_vsize,
      .prev_loaded_vend = prev_loaded_vend, .loaded_file_end = loaded_file_end,
      .dbg_line_rva = dbg_line_rva, .dbg_line_vs = dbg_line_vs, .dbg_info_rva = dbg_info_rva,
      .dbg_info_vs = dbg_info_vs, .dbg_abbrev_rva = dbg_abbrev_rva, .dbg_abbrev_vs = dbg_abbrev_vs,
      .dbg_line_raw = dbg_line_raw, .name_off_line = name_off_line, .name_off_info = name_off_info,
      .name_off_abbrev = name_off_abbrev, .strtab_size = strtab_size,
  };
  if (pe_check_layout(&ck, err) != 0) return -1;

                                                          
  pe_patch_sites(gen, api_slot, iat_slot_rva, data_rva);

                                            
  PeHdrPack hp = {
      .nsec_all = NSEC_ALL, .has_debug = HAS_DEBUG, .has_admin = HAS_ADMIN,
      .two_sec = TWO_SEC, .want_gui = gen->want_gui,
      .strtab_off = strtab_off, .size_of_image = size_of_image,
      .text_raw_size = text_raw_size, .data_raw_size = data_raw_size, .rsrc_raw_size = rsrc_raw_size,
      .hdr_size = hdr_size, .desc_rva = desc_rva, .desc_bytes = desc_bytes,
      .rsrc_rva = rsrc_rva, .rsrc_vsize = rsrc_vsize, .rsrc_raw_ptr = rsrc_raw_ptr,
      .idata_rva = idata_rva, .idata_vsize = idata_vsize,
      .idata_raw_size = idata_raw_size, .idata_raw_ptr = idata_raw_ptr,
      .entry_rva = entry_rva, .text_vsize = text_vsize, .text_sec_va = text_sec_va,
      .data_rva = data_rva, .data_vsize = data_vsize, .data_raw_ptr = data_raw_ptr,
      .dbg_line_vs = dbg_line_vs, .dbg_info_vs = dbg_info_vs, .dbg_abbrev_vs = dbg_abbrev_vs,
      .dbg_line_rva = dbg_line_rva, .dbg_info_rva = dbg_info_rva, .dbg_abbrev_rva = dbg_abbrev_rva,
      .dbg_line_rs = dbg_line_rs, .dbg_info_rs = dbg_info_rs, .dbg_abbrev_rs = dbg_abbrev_rs,
      .dbg_line_raw = dbg_line_raw, .dbg_info_raw = dbg_info_raw, .dbg_abbrev_raw = dbg_abbrev_raw,
      .name_off_line = name_off_line, .name_off_info = name_off_info, .name_off_abbrev = name_off_abbrev,
      .text_char = TEXT_SEC_CHAR, .data_char = DATA_SEC_CHAR, .idata_char = IDATA_SEC_CHAR,
      .has_stamp = HAS_STAMP, .stamp_rva = stamp_rva, .stamp_vs = stamp_vs,
      .stamp_rs = stamp_rs, .stamp_raw = stamp_raw,
  };
  pe_write_headers(out, &hp);
  while (out->len < hdr_size) buf_byte(out, 0);

                                                   
  PeBodyPack bp = {
      .two_sec = TWO_SEC, .has_admin = HAS_ADMIN, .has_debug = HAS_DEBUG,
      .has_stamp = HAS_STAMP, .ngroups = ngroups,
      .groups = groups,
      .code_len = code_len, .desc_rva = desc_rva, .hdr_size = hdr_size, .text_raw_size = text_raw_size,
      .data_raw_ptr = data_raw_ptr, .data_vsize = data_vsize, .data_raw_size = data_raw_size,
      .rsrc_raw_ptr = rsrc_raw_ptr, .rsrc_raw_size = rsrc_raw_size, .rsrc_rva = rsrc_rva,
      .idata_raw_ptr = idata_raw_ptr, .idata_raw_size = idata_raw_size,
      .stamp_raw = stamp_raw, .stamp_rs = stamp_rs, .stamp_data = stamp_data, .stamp_len = stamp_len,
      .mod_int_rva = mod_int_rva, .mod_dll_rva = mod_dll_rva, .mod_iat_rva = mod_iat_rva,
      .hint_item_rva = hint_item_rva,
      .dbg_line_raw = dbg_line_raw, .dbg_info_raw = dbg_info_raw, .dbg_abbrev_raw = dbg_abbrev_raw,
      .dbg_line_rs = dbg_line_rs, .dbg_info_rs = dbg_info_rs, .dbg_abbrev_rs = dbg_abbrev_rs,
      .strtab_off = strtab_off, .strtab_size = strtab_size,
      .dbg_line = dbg_line, .dbg_info = dbg_info, .dbg_abbrev = dbg_abbrev,
  };
  pe_write_sections(out, &bp, gen);

                                                         
                                                          
                                                                
                                                            
                                
                                                                       
                                    
                                                                                  
                                                                                       
                                                        
                                        
                                                          
                                                                                          
                                                                                     
                                               
                                                        
                                                   
                                  
                                                              
                                                     
                                     
  {
    const uint64_t lo = IMAGE_BASE;
    const uint64_t hi = IMAGE_BASE + (uint64_t)size_of_image;
                                                           
                                                          
    if (!HAS_DEBUG && loaded_file_end != out->len) {
      if (err) *err = "内部布局违规(I1/扫描域)：无调试节时 I1 扫描域必须覆盖整个文件（否则会漏扫绝对地址）——请检查 loaded_file_end 算式";
      return -1;
    }
    for (size_t i = hdr_size; i + 8 <= loaded_file_end; i++) {
      uint64_t v = 0;
      for (int k = 7; k >= 0; k--) v = (v << 8) | (uint64_t)out->data[i + (size_t)k];
      if (v >= lo && v < hi) {
                                                                   
                                                            
                                                                            
                                                                                
                                                                 
                                                             
                                                          
                                                             
                                                                   
                                                         
                                                                      
                                                                           
                                                         
                                                                          
        int rexw = (i >= 2) && ((out->data[i - 2] & 0xF8) == 0x48);
        int imm64_after_mov = rexw && ((out->data[i - 1] & 0xF8) == 0xB8);
        int moffs64 = rexw && ((out->data[i - 1] & 0xFC) == 0xA0);
        int aligned_slot = ((i & 7u) == 0);
        if (imm64_after_mov || moffs64 || aligned_slot) {
          if (err) *err = "内部布局违规(I1)：产物内出现指向本镜像的绝对地址（破坏位置无关性）——请改为 RIP 相对 / RVA 差值寻址";
          return -1;
        }
      }
    }
  }

                                                            
                                                                       
                                                                     
                                                
                                                              
                                        
  {
    const uint32_t SEC_TAB_OFF = 0x40 + 4 + 20 + 0xF0;                                               
    const uint32_t SCN_EXEC    = 0x20000000u;                                   
    const uint32_t SCN_WRITE   = 0x80000000u;                                 
    int n_exec = 0;                                                          
    for (uint32_t i = 0; i < (uint32_t)NSEC_ALL; i++) {
      const uint8_t *s = out->data + SEC_TAB_OFF + (size_t)i * 40;
      uint32_t c = (uint32_t)s[36] | ((uint32_t)s[37] << 8) |
                   ((uint32_t)s[38] << 16) | ((uint32_t)s[39] << 24);                             
                                                               
                                                                  
                                                       
      if ((c & SCN_WRITE) && (c & SCN_EXEC)) {
        if (err) *err = "内部布局违规(I14)：某节同时可写可执行（W|X 同页，硬化子集策略禁止）——请检查节特征位";
        return -1;
      }
      if (c & SCN_EXEC) n_exec++;
                                                            
                                                      
                                                
      if (i > 0 && (c & SCN_EXEC)) {
        if (err) *err = "内部布局违规(I15)：非代码节被标成可执行（数据/资源/调试节必须不可执行）——请检查节特征位";
        return -1;
      }
    }
    if (n_exec != 1) {
      if (err) *err = "内部布局违规(I15)：产物里可执行节的数量不是 1（入口点所在的 .text 必须且只能是唯一可执行节）——请检查节特征位";
      return -1;
    }
                                        
                                                                     
      
                                                                     
                                                                 
                                                                   
                                                       
                                                          
                                                 
                                             
                                                        
                                  
    {
      const uint32_t off = 0x58 + 0x70 + 12 * 8;
      uint32_t ir = (uint32_t)out->data[off] | ((uint32_t)out->data[off + 1] << 8) |
                    ((uint32_t)out->data[off + 2] << 16) | ((uint32_t)out->data[off + 3] << 24);
      uint32_t is = (uint32_t)out->data[off + 4] | ((uint32_t)out->data[off + 5] << 8) |
                    ((uint32_t)out->data[off + 6] << 16) | ((uint32_t)out->data[off + 7] << 24);
      if (ir == 0 || is == 0) {
        if (err) *err = "内部布局违规(I18)：IAT 数据目录（索引 12）为空 —— IAT 与导入目录不同页时本机 loader 靠它定位要放开的页，缺了导入解析会崩";
        return -1;
      }
      for (int k = 0; k < total; k++) {
        uint32_t sl = iat_slot_rva[k];
        if (sl < ir || sl + 8 > ir + is) {
          if (err) *err = "内部布局违规(I18)：IAT 数据目录没有覆盖到某个 IAT 槽（loader 会漏放开一页）——请检查目录 12 的 rva/size 算式";
          return -1;
        }
      }
      if (ir < idata_rva || ir + is > idata_rva + idata_vsize) {
        if (err) *err = "内部布局违规(I18)：IAT 数据目录指到了 .idata 区间之外（会把别的节当 IAT 放开）——请检查目录 12 的 rva/size 算式";
        return -1;
      }
    }

                                                                            
                                                            
                                                                      
                                                                    
                                                                
                                                       
    {
      uint32_t ns_prod = (uint32_t)out->data[0x46] | ((uint32_t)out->data[0x47] << 8);           
      uint32_t soh = 0;
      for (int k = 0; k < 4; k++) soh |= (uint32_t)out->data[0x58 + 0x3C + (size_t)k] << (8 * k);
      if ((int)ns_prod != NSEC_ALL) {
        if (err) *err = "内部布局违规(I19)：产物里的节数与编译器内部算的不一致（节表会有一个写不进去）——请检查 pe_nsec_all 与 NSEC_ALL 的口径";
        return -1;
      }
      if (soh < 0x148 + ns_prod * 40) {
        if (err) *err = "内部布局违规(I19)：SizeOfHeaders 盖不住节表（头会压住 .text 开头 ⇒ 产物一跑就崩）——请检查 pe_headers_size 算式";
        return -1;
      }
    }
                                                              
                                                                                      
                                                                        
                                                                                
                                                                           
                                                                                    
                                                                                      
                                                       
                                                                                     
                                                                    
                                                                                        
                                                                                 
                                                                                          
                                                                                                           
                                                                                               
                                     
                                                                                   
                                                                                      
                                                            
                                                             
                                                                                            
                                                                                              
                      
                                                           
                                                                       
                                                                  
                                 
                                                                           
                                                                       
                                                                                
                                                                         
                                                                
                        
    {
      uint32_t coff_ch = (uint32_t)out->data[0x56] | ((uint32_t)out->data[0x57] << 8);
      uint32_t dll_ch  = (uint32_t)out->data[0x9E] | ((uint32_t)out->data[0x9F] << 8);
      const uint32_t DYN_BASE = 0x0040u, HI_ENTROPY = 0x0020u, NX = 0x0100u;
      const uint32_t RELOCS_STRIPPED = 0x0001u;
                                                                       
                                                                    
                                                                        
                                                                             
      const int has_aslr_form      = ((dll_ch & (DYN_BASE | HI_ENTROPY | NX)) == (DYN_BASE | HI_ENTROPY | NX));
      const int is_legacy_nx_only  = ((dll_ch & (DYN_BASE | HI_ENTROPY | NX)) == NX);
      if (!has_aslr_form && !is_legacy_nx_only) {
        if (err) *err = "内部布局违规(I20)：产物缺少 ASLR 形态位（需 DYNAMIC_BASE|HIGH_ENTROPY_VA|NX_COMPAT = 0x0160）——请检查 opt_header 的 DllCharacteristics";
        return -1;
      }
                                                                            
                                                                   
      if ((coff_ch & RELOCS_STRIPPED) || (dll_ch & RELOCS_STRIPPED)) {
        if (err) *err = "内部布局违规(I21)：RELOCS_STRIPPED 与 DYNAMIC_BASE 同置 —— loader 不报错但 ASLR 静默失效（binutils 同样禁止该组合）";
        return -1;
      }
    }
  }

           
  for (int g = 0; g < ngroups; g++)
    for (int f = 0; f < groups[g].nfuncs; f++)
      free(groups[g].names[f]);

  return 0;
}
