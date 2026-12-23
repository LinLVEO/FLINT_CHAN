                                                    
#ifndef FLINT_H
#define FLINT_H

                                                      
                                            
#define FLINT_VERSION "0.1_20261219224044"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>                                                 

                                                
extern bool flint_safe_mode;
                                                               
                                                                            
                                            
extern bool flint_debug_info;
                                             
extern bool flint_stats;
                                                               
                                       
extern bool flint_strict;
void flint_stats_func_begin(const char *name);
void flint_stats_func_end(size_t npc_bytes);
void flint_stats_dump(void);

                           
typedef enum {
  TK_IDENT,                       
  TK_NUM,        
  TK_STR,                                                    
  TK_PUNCT,           
  TK_EOF,          
  TK_DBL,                                                           
  TK_NUM64,                                                     
                                                                          
                                                                            
                                               
} TokenKind;

typedef struct Token Token;
struct Token {
  TokenKind kind;
  Token *next;
  int val;                    
  char *loc;                  
  int len;               
  int line;                 
  char *sval;                                          
  int slen;                      
  double dval;                                                 
  long long lval;                                               
};

Token *tokenize(char *p, char *filename);                                   
                                                     
                                                                     
                                        
int src_file_index_of(char *loc);
int src_line_of(char *loc);
int src_file_count(void);                                       
char *src_file_name(int i);                    
void error_at(char *loc, char *fmt, ...);
void error(char *fmt, ...);

                                       
                                                
                                                                     
                                          
                                           
                                                        
extern int g_err_count;                                         
extern int g_err_recovering;                                          
extern jmp_buf g_err_jb;                                         

                               
                                                      
               
typedef enum {
  ND_NUM,          
  ND_STR,                                                       
  ND_VAR,                                   
  ND_ASSIGN,                            
       
  ND_ADD, ND_SUB, ND_MUL, ND_DIV, ND_MOD, ND_NEG,
                                              
  ND_POW,
                
  ND_BITAND, ND_BITOR, ND_BITXOR, ND_SHL, ND_SHR, ND_BITNOT,
                       
  ND_PRE_INC,             
  ND_PRE_DEC,             
  ND_POST_INC,            
  ND_POST_DEC,            
               
  ND_EQ, ND_NE, ND_LT, ND_LE, ND_GT, ND_GE,
                                      
  ND_ADD_ASSIGN, ND_SUB_ASSIGN, ND_MUL_ASSIGN, ND_DIV_ASSIGN, ND_MOD_ASSIGN,
                  
  ND_AND_ASSIGN, ND_OR_ASSIGN, ND_XOR_ASSIGN, ND_SHL_ASSIGN, ND_SHR_ASSIGN,
         
  ND_LOGAND, ND_LOGOR, ND_NOT,
             
  ND_RETURN,                  
  ND_EXPR_STMT,         
  ND_IF,                                                                 
  ND_WHILE,                                            
  ND_FOR,                                    
  ND_BLOCK,                          
                                   
  ND_BREAK,                                         
  ND_CONTINUE,                                                         
                    
  ND_CALL,                                                    
  ND_APICALL,                                                                         
                         
  ND_ADDR,                                                    
  ND_REF_BIND,                                                        
                           
  ND_FUNC_ADDR,                                                       
                        
  ND_DBL,                                                          
  ND_I2D,                                     
  ND_D2I,                                                  
                     
  ND_DEREF,                                                         
                           
  ND_NEW,                                                              
  ND_SHARED_ACQUIRE,                                                             
                                                              
                             
  ND_TERN,                                                         
  ND_SWITCH,                                                                 
                                                                      
  ND_CASE,                                                        
                                                                         
                                  
  ND_NUM64,                                                
  ND_I2L,                                                     
  ND_L2I,                                             
  ND_U2L,                                                                
                                                                       
                                                                        
                                                               
                                     
                                                                              
                                                                          
                                                                            
                                                                                 
                                        
                                                            
  ND_CAST,
                                                               
                                                             
                                                         
                                                           
                                                                          
                                                
                                                                           
  ND_STRUCT_ZERO, ND_STRUCT_COPY,
} NodeKind;

                           
typedef enum {
  TY_INT,                                                                         
  TY_PTR,                                                       
  TY_ARR,                                   
  TY_STRUCT,                                              
  TY_CHAR,                                                             
                                                         
  TY_DOUBLE,                                                          
                                                                    
  TY_FUNCPTR,                                                              
                                                                           
                                                                            
                                                                       
  TY_INT64,                               
                                                                
                                                              
                                                  
                                                                 
                                                                        
                                                     
                                                                
                                                              
                                             
                                                                     
                                    
                                                        
                                                           
  TY_UINT8,                                               
  TY_UINT32,                                                      
  TY_UINT64,                                                    
} Type;

                                    
                                                                        
                                                           
                                                       
                                                
static inline bool ty_uns(int ty) {                      
  return ty == TY_UINT8 || ty == TY_UINT32 || ty == TY_UINT64;
}
static inline bool ty_is8(int ty) {                     
  return ty == TY_CHAR || ty == TY_UINT8;
}
static inline bool ty_is32(int ty) {                                               
  return ty == TY_INT || ty == TY_UINT32;
}
static inline bool ty_is64(int ty) {                                   
  return ty == TY_INT64 || ty == TY_UINT64;
}
static inline bool ty_isint(int ty) {                                      
  return ty_is8(ty) || ty_is32(ty) || ty_is64(ty);
}
                                            
static inline int ty_sgn(int ty) {
  return ty == TY_UINT8 ? TY_CHAR : ty == TY_UINT32 ? TY_INT : ty == TY_UINT64 ? TY_INT64 : ty;
}
                                                                 
                                        
static inline int ty_rank(int ty) {
  return ty_is8(ty) ? 0 : ty_is32(ty) ? 1 : ty_is64(ty) ? 2 : 3;
}

                   
typedef struct {
  char *name;        
  int ty;                                                                
                                                                                 
  int elem;                                                                
                                                                  
                                                       
  int arr_len;                             
  int offset;                                                   
  int sid;                                                                   
                                                                           
} StructField;

typedef struct {
  char *name;                  
  int nfields;
  StructField fields[128];                                                  
                                                                                
                                                                                    
                                                                                    
  int size;                                                                
                                                                   
                                                           
                                                                       
                                                            
  int align;
} StructDef;

typedef struct Node Node;
struct Node {
  NodeKind kind;
  Node *lhs;
  Node *rhs;
  Node *els;                       
  Node *init;                      
  Node *cond;                           
  Node *inc;                      
  Node *next;                                
  int val;                  
  long long lval;                                                   
  double dval;                                        
  char *str;                                        
  int str_len;                  
  int offset;                                   
  int func_index;                                  
  int api_index;                                           
  int nargs;                          
  int ty;                                                 
                                                                            
                                                                                  
                                                                                           
                                                                           
  int elem_ty;                                                          
                                                                              
  int struct_idx;                                                        
  bool is_ref;                                 
                                                           
                                                                     
                                           
  bool is_global;
  bool is_void;                                 
  bool is_own;                                                
  bool is_share;                                                  
  bool is_default;                                          
  int label_id;                                                  
  int fn_sig;                                                                          
                                                                                      
                                                           
                                                                
                                                                     
  int fp_tmp;
                                                            
                                                                 
                                                                        
                                                     
  int sret_ok;
  char *loc;                                                       
                                                                    
                                                                    
                                                                        
  int line;
  int file;
};

                                           
                                                            
                                                 
bool expr_is_dbl(Node *n);
Node *expr_widen_dbl(Node *n);                                              

                                                      
                                                                   
                                        
bool expr_is_i64(Node *n);                                                  
Node *expr_widen_i64(Node *n);                                                
                                                                       
                                                                 
                                                                       
                                                     
int  expr_ty_of(Node *n);
bool expr_is_u64(Node *n);                                          
bool expr_is_u32(Node *n);                                          
bool expr_is_uns(Node *n);                                             
Node *expr_widen_to64(Node *n, bool dst_uns);                                     
                                          
                                                          
                                                                   
                                                                      
                                                           
                                                                       
                                                    
                                                  
int ty_value_bytes(int ty);                                                                                         
int ty_arr_stride(int ty);                                                            

                                                 
                                                                
                                                               
                                                                                       
                                                           
  
                                                                              
                                                                         
                                                                    
                                             
                                                                        
                                                       
                                                                      
#define FLINT_TEXT_RVA 0x1000                                             
#define FLINT_TEXT_RAW 0x200                                                                  
                                                                  
                                                                       
                                                      
                                                             
#define FLINT_IMAGE_BASE 0x140000000ULL
                                               
                                                                          
                                                                     
                                                                            
                                                                                
int pe_nsec_all(int two_sec, int has_admin, int has_debug, int has_stamp);
uint32_t pe_headers_size(int nsec_all);
                                            
                                                                       
                                                                
                                  
                                                                    
#define FLINT_MAX_TEXT 0x1000000                      
#define FLINT_MAX_DATA 0x1000000                                                 

                
typedef struct {
  char *name;
  int len;
  int ty;                                                                         
                                                                                  
  int elem_ty;                                   
                                                                   
                                                                                            
  int arr_len;                            
                                                                          
                  
                                                                                                 
                                                                                       
                                                                                                   
                                                                               
  int struct_idx;
                                                                            
                                                               
                                                                    
  int fn_sig;
  int size;                   
  int doff;                                                 
  int init_len;                                                  
                                                                           
                                                        
                                                                 
                                                                      
                                                                    
                                                                   
  uint8_t *init;
} GlobalVar;

                               
                                                     
                                                   
  
                                                                        
                                                                                 
                                                                                                           
                                                                                                  
                                                                                                         
                                                                            
                                                                                    
                                                                              
                                                              
                                               
                                                                
                                                
#define FUNC_MAX_ARGS 32

                                              
                                                                        
                                                                                      
                                                         
                                                                        
                                                           
                                                              
#define PARSE_MAX_DEPTH 512

                                                                
                                                                              
                                                       
                                                                               
                                                                   
#define FLINT_STRBUF_CAP 4096
#define FLINT_STRBUF_CAP_S "4096"

                                          
                                               
                                                          
                                                           
                                                         
                       
                                                                                  
                                                              
                                                             
                                                                                         
                                                       
typedef struct {
  char *name;                                              
  char type[64];                       
  int slot;                                     
  int line;                                    
  unsigned char kind;                              
} DebugVar;

typedef struct {
  char *name;                
  bool is_main;                                  
  bool ret_void;                                        
  int ret_ty;                                                                      
  int ret_elem;                                                                    
  int ret_struct;                                               
  int nargs;                                                      
                                                                    
                                                        
                                                                     
                                                           
                                                                      
  int retbuf_off;
  int param_offsets[FUNC_MAX_ARGS];                     
  bool param_ref[FUNC_MAX_ARGS];                        
  int param_ty[FUNC_MAX_ARGS];                                                    
                                                                         
                                                    
  int param_sig[FUNC_MAX_ARGS];                                     
                                                                        
                                                                  
  Node *body;                     
  int var_count;                                                
                                                                                      
                                                              
                                                             
                                                              
                                         
  int frame_bytes;
                                                                  
                                                               
                                                
                                                  
                                        
  int frame_size;                                                             
  int push_bytes;                                              
  int ret_addr_off;                                                  
  int saved_regs[8];                                                          
  int nsaved;                              
  size_t prolog_len;                                                  
  size_t epilog_off;                                       
  size_t epilog_len;                                                     
  DebugVar *dbg_vars;                                               
  int ndbg_vars;
} FuncDef;

                                             
                                                                             
                                                                               
                                                                       
                                                                       
                                                                   
                                                           
                                                            
#define API_MAX_ARGS 16

                                                                
                                                                
                                              
                                                            
                                                              
#define IMPORT_DLL_NAME_MAX 63
int  pe_import_module_name_len(const char *declared);                                  
void pe_import_module_name(const char *declared, char *out, size_t cap);

typedef struct {
  char *dll;                            
  char *name;                                  
  char *import_name;                                                                          
  int nargs;                                  
  bool ret_void;                 
  int ret_ty;                                                                       
                                                                                          
                                                                          
                                                                                  
                                                                                                
                                                           
                                                                  
  int param_ty[API_MAX_ARGS];
} ApiDef;

                                        
                                                      
                                                  
#define FN_SIG_NONE (-1)
                                                            
                                               
                                                
  
                                                             
                                                    
                                                                      
typedef struct {
  bool ret_void;                         
  int  ret_ty;                                                        
  int  ret_elem;                                               
  int  ret_struct;                                                 
  int  nargs;                                                            
  int  param_ty[FUNC_MAX_ARGS];                                                                  
  int  param_sig[FUNC_MAX_ARGS];                                  
} FuncSig;

                                                                 
                                                        

                                                 
                                                    
                                  
typedef struct { char *name; int value; Token *tok; } EnumConst;

typedef struct {
  FuncDef *funcs;                      
  int nfuncs;
  int main_index;                                
  StructDef *structs;                           
  int nstructs;
  int structs_cap;
  ApiDef *apis;                                
  int napis;
  int apis_cap;
                                                                              
                                               
  GlobalVar *globals;
  int nglobals;
  int globals_cap;
  int data_size;                                           
  int api_alloc;                                                              
  int api_free;                                                        
                                                   
  FuncSig *sigs;
  int nsigs;
  int sigs_cap;
                                               
  EnumConst *enums;
  int nenums;
  int enums_cap;
} Program;

Program parse(Token *tok);

                                              
            
typedef struct {
  uint8_t *data;
  size_t len;
  size_t cap;
} Buf;

void buf_init(Buf *b);
void buf_byte(Buf *b, uint8_t x);                   
void buf_bytes(Buf *b, const uint8_t *p, size_t n);
void buf_u32(Buf *b, uint32_t x);                      
void buf_u64(Buf *b, uint64_t x);                      
                            
void buf_patch_u32(Buf *b, size_t off, uint32_t x);

                                                        
                                               
                                             
typedef struct {
  size_t off;                           
  int label;                  
} Patch;

                                                 
typedef struct {
  size_t off;                                 
  int target;                              
} ExtCall;

                                                 
                                              
typedef struct {
  size_t off;                                    
  char *str;                                
  int len;                
  size_t str_off;                    
} StrRef;

                                                    
                                                  
typedef struct {
  size_t off;                                           
  int api;                         
} ApiCallRef;

                                                       
                                                
typedef struct {
  size_t off;                                    
  int target;                               
} FuncAddrRef;

                                                                  
                                       
                                                                      
                                                                        
                                                                   
                                           
typedef struct {
  unsigned long long bits;                             
  size_t *offs;                                                  
  size_t noffs;
  size_t offs_cap;
} DblRef;

                                                             
                                                                
                                                  
                                                    
typedef struct {
  size_t off;                           
  int gi;                            
} GUse;

                                                                      
                                                         
                                                                
                                        
typedef struct {
  int file;                                           
  int line;                 
  size_t off;                       
  size_t len;          
} DebugRow;

                                                       
                                                                          
                                                                      
typedef struct {
  size_t off;                      
  size_t len;                  
  const char *name;                                        
                                                              
  int frame_size;                                                  
  int push_bytes;                             
  int ret_addr_off;                             
  int saved_regs[8];                                                     
  int nsaved;
  size_t prolog_len;                     
  size_t epilog_off;                    
  size_t epilog_len;             
                    
  DebugVar *vars;                                                      
  int nvars;
} DebugFuncSpan;

typedef struct {
  Buf code;                      
  Patch *patches;                        
  size_t npatches;                  
  size_t patches_cap;
  size_t *label_pos;                              
  bool *label_set;                               
  size_t nlabels;                           
  size_t labels_cap;
  int exit_label_id;              
  ExtCall *exts;                               
  size_t nexts;
  size_t exts_cap;
  StrRef *strrefs;                                  
  size_t nstrrefs;
  size_t strrefs_cap;
  ApiCallRef *apicalls;                              
  size_t napicalls;
  size_t apicalls_cap;
  FuncAddrRef *funcaddrs;                                       
  size_t nfuncaddrs;
  size_t funcaddrs_cap;
  DblRef *dblrefs;                                                    
  size_t ndblrefs;
  size_t dblrefs_cap;
  GUse *guses;                                                        
  size_t nguses;
  size_t guses_cap;
  bool is_main;                                                  
  bool ret_char;                                                                 
                                                                           
  bool ret_dbl;                                                                        
                                                                             
                                              
  int ret_ty;                                       
                                                           
                                                         
  int ret_struct;
  int retbuf_off;
  Program *prog;                                 
  size_t disp_off;                                                   
  int scratch_off;                                                       
                                                                
                                                                              
                                                      
  struct { int brk; int cont; bool is_switch; } *loops;
  int nloops;
  int loops_cap;
                                                          
                                             
                                                                  
  DebugRow *dbg;
  size_t ndbg;
  size_t dbg_cap;
} FuncCtx;

                                       
                                                         
                                                                
                                        
                                                  
typedef struct {
  Buf code;                                      
  size_t disp_off;                                                                
  ApiDef *apis;                                                                
  int napis;
  ApiCallRef *api_sites;                                                    
  size_t napi_sites;
  size_t api_sites_cap;
                                                                  
  GlobalVar *globals;
  int nglobals;
  int data_size;
  uint32_t data_rva;
                                                 
                                                                       
                                                                         
                                            
  GUse *guses;
  size_t nguses;
  size_t guses_cap;
                                                                               
                                                                   
                                                           
                                              
  int want_admin;
                                                                                           
                                                    
                                                                  
                                                                           
                                  
                              
  int want_gui;
                                                                                
                                                                                          
                                                   
                                                       
                                                                        
                                                                    
  int want_debug;
  int want_stamp;
                                                                    
                                                
  DebugRow *dbg_rows;
  size_t ndbg_rows;
  size_t dbg_rows_cap;
  DebugFuncSpan *dbg_funcs;
  int ndbg_funcs;
  size_t dbg_funcs_cap;
} GenResult;

                                                            
                                                                             
                                                                   
                                                                           
                                                           
                                                                        
void debug_build_line(GenResult *gen, uint32_t text_rva, Buf *out);
void debug_build_info(GenResult *gen, uint32_t text_rva, uint32_t line_sec_off, Buf *out);
void debug_build_abbrev(Buf *out);
void debug_build_tsv(GenResult *gen, uint32_t text_rva, uint32_t text_raw_ptr,
                     const char *exe_name, Buf *out);
                                                              
                                                                      
                                                           
                                                                 
                                                           
                                                                      
void debug_build_map(GenResult *gen, uint32_t text_rva, uint32_t text_raw_ptr,
                     uint32_t data_rva, int full, const char *exe_name, Buf *out);
int decompile_write(Program *prog, GenResult *gen, const char *path, const char *exe_name);

          
                                                       
                                        
                                                                   
GenResult codegen_main(Program prog);                    

                                              
                                                   
                                                       
                                                                    
                                                                  
                                                    
                                          
                                                              
                                            
int pe_build(GenResult *gen, Buf *out, char **err);
#endif
