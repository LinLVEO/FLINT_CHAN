                                        
                                                           
                                                                   
                                                                  
                            
              
                                                            
                                            
                                  
                                                          
                   
                                                        
                                               
                           
                                                       
                                           
                                            

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flint.h"

                                                
                                                  
bool flint_safe_mode = false;
                                                                  
                                                      
bool flint_strict = false;
static const char *mod_of_loc(char *loc);
static char *qual_name(Token *name);
                                         
static const char *ty_name(int ty);
                                                 
static int usual_arith_ty(int a, int b);
static int int_promote(int t);

             
typedef struct LVar LVar;
struct LVar {
  LVar *next;
  char *name;
  int len;
  int offset;
  int ty;                                                     
  int elem_ty;                                                                
  int arr_len;                                                  
  int cols;                                                     
                                                                                    
                                                           
  int struct_idx;                                                         
  bool is_ref;                              
  bool is_global;                                              
                                                                    
  bool is_own;                                         
  bool is_share;                                                     
  int fn_sig;                                                               
                                                  
                                                                  
                                                  
                                                                  
                                                                             
                                                         
                                                                    
  int elem_ptr_ty;
                                                                   
                                      
  int line;
  bool is_param;
                                             
  bool no_init;                                       
  bool may_inited;                                             
  LVar *all_next;                                                  
};

typedef struct Scope Scope;
struct Scope {
  Scope *prev;
  LVar *vars;               
};

typedef struct {
  Token *tok;
  Scope *scope;
  int var_count;
  int next_offset;
  LVar *all_lvars;                                              
                                                                 
  Program *prog;                         
  bool fn_ret_void;                                        
  int scope_nest;                                        
  int loop_nest;                                                                    
  int switch_nest;                                                                    
  bool fn_ret_dbl;                                                                 
  int fn_ret_ty;                                                          
  int depth;                                                               
                                                             
                                                       
  int fn_ret_struct;
  int fn_retbuf_off;
} Parser;

                 
//@fn 1 8411c701a1ae3be5049ef9224d75248f7987f02f109a9fb824feecbff9991ac2 #01401
static bool is_punct(Token *tok, char op) {
  return tok->kind == TK_PUNCT && tok->len == 1 && *tok->loc == op;
}

//@fn 1 b95d977ad290aaca082fa820469cb5482018fa53552027a1d95d561489e87efd #01402
static bool is_ident(Token *tok, char *s) {
  if (tok->kind != TK_IDENT) return false;
  if (tok->len == (int)strlen(s) && strncmp(tok->loc, s, tok->len) == 0) return true;
                                                                        
                                                                  
  if (strcmp(s, "int") == 0 && tok->len == 6 && strncmp(tok->loc, "int_32", 6) == 0) return true;
  return false;
}

                                           
                                                  
                                                           
                                               
                                                                        
//@fn 1 cd421d6dfb9f9888b8bb7a4f4ca169a4d65159f12b90831ba5bb986c80d535df #01403
static int type_kw_of(Token *t) {
  if (!t || t->kind != TK_IDENT) return -1;
  if (is_ident(t, "int"))     return TY_INT;                    
  if (is_ident(t, "int_64"))  return TY_INT64;
  if (is_ident(t, "char"))    return TY_CHAR;
  if (is_ident(t, "double"))  return TY_DOUBLE;
  if (is_ident(t, "uint_8"))  return TY_UINT8;             
  if (is_ident(t, "uint_32")) return TY_UINT32;
  if (is_ident(t, "uint_64")) return TY_UINT64;
  return -1;
}
                                             
//@fn 1 c23081ff2196252ea5778526f24894f8944f28e3c571b45fa46fd85ff2bccc6c #01404
static int type_kw_int(Token *t) {
  int ty = type_kw_of(t);
  return (ty == TY_DOUBLE) ? -1 : ty;
}

//@fn 1 38328f91330652f3f4a0a6cabf8384007918053c10b1881a7f686ec84cac0dbf #01405
static Token *skip(Parser *p, char op) {
  if (!is_punct(p->tok, op)) error_at(p->tok->loc, "期望 '%c'", op);
  p->tok = p->tok->next;
  return p->tok;
}

//@fn 1 c9ba9e15384cfeaede7bb96be00c8102a0fae87a06f0c57f179213322651ab00 #01406
static bool consume(Parser *p, char op) {
  if (is_punct(p->tok, op)) { p->tok = p->tok->next; return true; }
  return false;
}

//@fn 1 b63a07d297109d41ed64941de9dbc1887d972983e60bcfccae2c1d5e029f766e #01407
static bool is_punct_str(Token *tok, char *s) {
  return tok->kind == TK_PUNCT && tok->len == (int)strlen(s)
      && strncmp(tok->loc, s, tok->len) == 0;
}

//@fn 1 5f7729938f213271589cc46770248a1ae443f8e1594544963ff2c69e822be2ad #01408
static bool consume_str(Parser *p, char *s) {
  if (is_punct_str(p->tok, s)) { p->tok = p->tok->next; return true; }
  return false;
}

//@fn 1 205c968d676d7df539180a20fea45fab979b85d6cbcdf18b092c667e458260ac #01409
static bool consume_ident(Parser *p, char *s) {
  if (is_ident(p->tok, s)) { p->tok = p->tok->next; return true; }
  return false;
}

//@fn 1 e61eab05d795b6713df5210d347813440a4f911c045184e646015d15f75d1e55 #01410
static bool is_keyword(Token *tok) {
  return is_ident(tok, "int") || is_ident(tok, "char") || is_ident(tok, "void") || is_ident(tok, "return")
      || is_ident(tok, "if") || is_ident(tok, "else") || is_ident(tok, "while")
      || is_ident(tok, "for") || is_ident(tok, "new") || is_ident(tok, "own")
      || is_ident(tok, "share") || is_ident(tok, "ptr") || is_ident(tok, "double")               
      || is_ident(tok, "int_64")                                   
      || is_ident(tok, "uint_8") || is_ident(tok, "uint_32") || is_ident(tok, "uint_64")           
      || is_ident(tok, "switch") || is_ident(tok, "case") || is_ident(tok, "default");          
                                                
                                                                
                                                                          
                                                     
                                                           
}

                             
//@fn 1 8ee07cb7b47ec6434a625576fef92723156b124068fa8b0065f861abb169651a #01411
static int align_up(int v, int a) {
  return (v + a - 1) / a * a;
}

              
//@fn 1 d6122c6b594402264977264ba96fe6af03d3c532467afd3f16f30200ed301b52 #01412
static void scope_push(Parser *p) {
  Scope *s = calloc(1, sizeof(Scope));
  s->prev = p->scope;
  p->scope = s;
}

//@fn 1 c15d29015923c3087215941288831394bde065f95a2e4af21c6f8e773c6e2d8c #01413
static void scope_pop(Parser *p) {
  p->scope = p->scope->prev;
}

                
//@fn 1 5461aaa5ca32a34040da2fbb9f7f28abe07bc311da5e07ecbf803983dbc05f3b #01414
static LVar *find_in_scope(Scope *s, Token *tok) {
  for (LVar *v = s->vars; v; v = v->next)
    if (v->len == tok->len && strncmp(v->name, tok->loc, tok->len) == 0)
      return v;
  return NULL;
}

                      
//@fn 1 a3d72dbfafe7284a75206b741e2a020d7e2a1b013c8efdaf07340756adf6b6e3 #01415
static LVar *find_lvar(Parser *p, Token *tok) {
  for (Scope *s = p->scope; s; s = s->prev) {
    LVar *v = find_in_scope(s, tok);
    if (v) return v;
  }
  return NULL;
}

                                                 
//@fn 1 6efa8cfb525428f832ca00fa13ecf4074c85130354e576c1993a086f820f2cba #01416
static int find_global(Program *prog, Token *tok) {
  const char *m = mod_of_loc(tok->loc);
  if (m) {
    int ml = (int)strlen(m);
    char buf[1024];
    if (ml + 2 + tok->len < (int)sizeof(buf)) {
      memcpy(buf, m, (size_t)ml);
      buf[ml] = ':'; buf[ml + 1] = ':';
      memcpy(buf + ml + 2, tok->loc, (size_t)tok->len);
      int need = ml + 2 + tok->len;
      for (int i = 0; i < prog->nglobals; i++)
        if (prog->globals[i].len == need && strncmp(prog->globals[i].name, buf, (size_t)need) == 0)
          return i;
    }
  }
  for (int i = 0; i < prog->nglobals; i++)
    if (prog->globals[i].len == tok->len
        && strncmp(prog->globals[i].name, tok->loc, tok->len) == 0)
      return i;
  return -1;
}

                                                      
//@fn 1 732e0d3f25d8f528318659a0d83f78a733e09f59dc50814b36369e921318b426 #01417
static int find_enum(Program *prog, Token *tok) {
  const char *m = mod_of_loc(tok->loc);
  if (m) {
    int ml = (int)strlen(m);
    char buf[1024];
    if (ml + 2 + tok->len < (int)sizeof(buf)) {
      memcpy(buf, m, (size_t)ml);
      buf[ml] = ':'; buf[ml + 1] = ':';
      memcpy(buf + ml + 2, tok->loc, (size_t)tok->len);
      int need = ml + 2 + tok->len;
      for (int i = 0; i < prog->nenums; i++)
        if ((int)strlen(prog->enums[i].name) == need
            && strncmp(prog->enums[i].name, buf, (size_t)need) == 0)
          return i;
    }
  }
  for (int i = 0; i < prog->nenums; i++) {
    EnumConst *e = &prog->enums[i];
    if ((int)strlen(e->name) == tok->len && strncmp(e->name, tok->loc, (size_t)tok->len) == 0)
      return i;
  }
  return -1;
}

//@fn 1 9d1c9a1023e02ffff8ddafa45eee5247c38850998a4c5726bd3eb26bb99cf2dd #01418
static void add_enum_const(Program *prog, Token *tok, int value) {
  if (prog->nenums >= prog->enums_cap) {
    prog->enums_cap = prog->enums_cap ? prog->enums_cap * 2 : 8;
    prog->enums = realloc(prog->enums, sizeof(EnumConst) * (size_t)prog->enums_cap);
    if (!prog->enums) error_at(tok->loc, "内存不足：枚举常量表扩容失败");
  }
  char *nm = qual_name(tok);
  prog->enums[prog->nenums].name = nm;
  prog->enums[prog->nenums].value = value;
  prog->enums[prog->nenums].tok = tok;
  prog->nenums++;
}

                                     
                                                                    
                                                              
                                                   
                                                                
static bool parse_const_int(Parser *p, long long *out);

//@fn 1 0a884ccace51475a1f146f52f4e0aebc43806d5599b06e5dfb208ca93e1a12ac #01419
static bool const_int_primary(Parser *p, long long *out) {
  Token *t = p->tok;
  if (t->kind == TK_NUM)   { *out = t->val;  p->tok = t->next; return true; }
  if (t->kind == TK_NUM64) { *out = t->lval; p->tok = t->next; return true; }
  if (is_punct(t, '(')) {
    p->tok = t->next;
    if (!parse_const_int(p, out)) return false;
    if (!is_punct(p->tok, ')')) return false;
    p->tok = p->tok->next;
    return true;
  }
  if (is_punct(t, '-') || is_punct(t, '+') || is_punct(t, '~')) {
    char op = *t->loc;
    p->tok = t->next;
    long long v = 0;
    if (!const_int_primary(p, &v)) return false;
    *out = (op == '-') ? -v : (op == '~') ? ~v : v;
    return true;
  }
  if (t->kind == TK_IDENT && !is_keyword(t)) {
    int ei = find_enum(p->prog, t);
    if (ei >= 0) { *out = p->prog->enums[ei].value; p->tok = t->next; return true; }
  }
  return false;
}

//@fn 1 38922c20a230aebf9ab70071033fc3c38506ec0fe27e08a806946cd4e40248aa #01420
static bool const_int_mul(Parser *p, long long *out) {
  if (!const_int_primary(p, out)) return false;
  for (;;) {
    char op;
    if (is_punct(p->tok, '*')) op = '*';
    else if (is_punct(p->tok, '/')) op = '/';
    else if (is_punct(p->tok, '%')) op = '%';
    else break;
    Token *opt = p->tok;
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_primary(p, &rhs)) return false;
    if (op == '*') {
                                                
      *out = (long long)((unsigned long long)*out * (unsigned long long)rhs);
    } else {
      if (rhs == 0) { error_at(opt->loc, "数组长度常量表达式里不能除以 0"); return false; }
      if (op == '/') *out = *out / rhs;
      else           *out = *out % rhs;
    }
  }
  return true;
}

//@fn 1 577fe8db947f224276afa0538fbc4969480e572120e19df2762329613cee0bbf #01421
static bool const_int_add(Parser *p, long long *out) {
  if (!const_int_mul(p, out)) return false;
  for (;;) {
    char op;
    if (is_punct(p->tok, '+')) op = '+';
    else if (is_punct(p->tok, '-')) op = '-';
    else break;
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_mul(p, &rhs)) return false;
    if (op == '+') *out = (long long)((unsigned long long)*out + (unsigned long long)rhs);
    else           *out = (long long)((unsigned long long)*out - (unsigned long long)rhs);
  }
  return true;
}

//@fn 1 2b5fa16960ca243623dcc068bc0e224d1f8fc4dd3321ed219a88b5d97b1b2fe3 #01422
static bool const_int_shift(Parser *p, long long *out) {
  if (!const_int_add(p, out)) return false;
  for (;;) {
    char op;
    if (is_punct_str(p->tok, "<<")) op = 'L';
    else if (is_punct_str(p->tok, ">>")) op = 'R';
    else break;
    Token *opt = p->tok;
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_add(p, &rhs)) return false;
    if (rhs < 0 || rhs > 63)
      error_at(opt->loc, "数组长度常量表达式的位移位数须在 0..63（得到 %lld）", rhs);
    if (op == 'L') *out = (long long)((unsigned long long)*out << rhs);
    else           *out = *out >> rhs;
  }
  return true;
}

//@fn 1 9ea8b7225381c746e8de7dfb768e20777dc6c050303cf077af2d6e05693687b3 #01423
static bool const_int_and(Parser *p, long long *out) {
  if (!const_int_shift(p, out)) return false;
  while (is_punct(p->tok, '&')) {
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_shift(p, &rhs)) return false;
    *out = *out & rhs;
  }
  return true;
}

//@fn 1 f334c22b21c5fa7c86e9e3a8a0e22a6ba73604e221e53a24622566bf2ad9312e #01424
static bool const_int_xor(Parser *p, long long *out) {
  if (!const_int_and(p, out)) return false;
  while (is_punct(p->tok, '^')) {
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_and(p, &rhs)) return false;
    *out = *out ^ rhs;
  }
  return true;
}

//@fn 1 e06526ac1a256c3906a511101278facfd48a6a0d2a3805a13f2b9b9f9b9ed364 #01425
static bool const_int_or(Parser *p, long long *out) {
  if (!const_int_xor(p, out)) return false;
  while (is_punct(p->tok, '|')) {
    p->tok = p->tok->next;
    long long rhs = 0;
    if (!const_int_xor(p, &rhs)) return false;
    *out = *out | rhs;
  }
  return true;
}

//@fn 1 a1d9961d9c739ff25e8d411f60fab8add95fae51e04560489c3e5faaa49993ee #01426
static bool parse_const_int(Parser *p, long long *out) {
  return const_int_or(p, out);
}

                                                                     
                                                                         
                                  
//@fn 1 5c122f04696831b60d533adbe333fec4aa76284154268886cbeb9a769f602d4b #01427
static LVar *new_lvar(Parser *p, Token *tok, bool ref, int ty, int arr_len, int cols,
                      int struct_idx, int elem_ty) {
  if (find_in_scope(p->scope, tok))
    error_at(tok->loc, "变量 '%.*s' 重复声明", tok->len, tok->loc);
  LVar *v = calloc(1, sizeof(LVar));
  v->name = malloc(tok->len + 1);
  memcpy(v->name, tok->loc, tok->len);
  v->name[tok->len] = '\0';
  v->len = tok->len;
  v->offset = p->next_offset;
  v->ty = ty;
  v->elem_ty = elem_ty;                                                    
  v->arr_len = arr_len;
  v->cols = cols;                                     
  v->struct_idx = struct_idx;
  v->is_ref = ref;
  v->fn_sig = FN_SIG_NONE;                                  
  v->line = src_line_of(tok->loc);                            
                                                            
                                                                          
                                                                     
                                                         
                                                           
  long long _nelem = (long long)arr_len * (cols > 0 ? cols : 1);
  if (cols > 0 && _nelem > 0x1FFFFFFFLL)                               
    error_at(tok->loc, "二维数组总长过大（行×列 = %lld）——帧槽累计超 2GB 上限", _nelem);
  int _elem_esz = ty_arr_stride(elem_ty);                                                       
  int slots;
  if (ty == TY_ARR) {
    slots = ty_is8(elem_ty) ? (int)_nelem : (int)((_elem_esz * _nelem + 7) / 8);
  } else if (ty == TY_STRUCT) {
                                                       
                                                                
                                                                      
                                                                 
                                                         
    long long per = (p->prog->structs[struct_idx].size + 7) / 8;
    long long n = arr_len > 0 ? (long long)arr_len : 1LL;
    if (per * n > 0x1FFFFFFFLL)                           
      error_at(tok->loc, "结构体数组总长过大（帧槽累计超 2GB 上限）");
    slots = (int)(per * n);
  } else {
    slots = 1;                                                  
  }
                                                                        
                           
                                                                          
                                            
                                                
                                                        
                                                                           
                                                                              
                                                                     
  long long alloc_ll = 8LL * slots;
  if (ty == TY_INT && slots == 1 && !ref) alloc_ll = 4;
                                                               
                                                                                
                                                       
  if ((long long)p->next_offset + alloc_ll > 0x7FFFFFFFLL)
    error_at(tok->loc, "变量/数组/结构体总长过大（帧槽累计超 2GB 上限）");
  int alloc = (int)alloc_ll;                                                     
                                          
                                                                   
                                                               
                                      
                                            
                                                                                     
                                             
                                                                        
                                                                       
  v->offset = p->next_offset - 8 + alloc;
  p->next_offset += alloc;
  p->var_count += slots;
  v->next = p->scope->vars;
  p->scope->vars = v;
                                         
  v->all_next = p->all_lvars;
  p->all_lvars = v;
  return v;
}

                                                             
                               
//@fn 1 77947a442b4d6d1bcff9db6523f76aa7dd1dc0d49441f8a413949ce06362662d #01428
static LVar *lv_by_offset(LVar *all, int off) {
  for (LVar *v = all; v; v = v->all_next)
    if (v->offset == off) return v;
  return NULL;
}

               
                                                                                  
                                              
                                                             
                                                                 
static char *g_stmt_loc = NULL;

//@fn 1 52c3f5121e60c808b0b48ea7e669c85b1156fb0a13caf4ed690b1cdf9a2ccfa2 #01429
static Node *new_node(NodeKind kind, Node *lhs, Node *rhs) {
  Node *n = calloc(1, sizeof(Node));
  n->kind = kind;
  n->lhs = lhs;
  n->rhs = rhs;
  n->fn_sig = FN_SIG_NONE;                                      
                                                             
  if (g_stmt_loc) { n->line = src_line_of(g_stmt_loc); n->file = src_file_index_of(g_stmt_loc); }
  else { n->line = 0; n->file = -1; }
  return n;
}

static Node *new_var_node(int offset, bool is_ref, int ty, int struct_idx, int elem_ty);                    

                                              
                                           
                                                 
                                     
                                                      
                                                     
//@fn 1 8420f6aa53fdad86a6f9e8efcf75cc9a24baa1670085c31de5a9d7123cd0c04d #01430
static void sret_attach_arg(Node *call, Node *hidden) {
  hidden->next = call->rhs;                                  
  call->rhs = hidden;
  call->nargs++;
  call->sret_ok = 1;
}

                                      
                                                  
                                                             
//@fn 1 2316c40b18a1e869f4427a6d06116250032690aa39b2fb966da48d234a8909c4 #01431
static Node *sret_dst_addr(Node *lv) {
  Node *cpy = new_node(ND_VAR, NULL, NULL);
  cpy->offset = lv->offset;
  cpy->ty = TY_STRUCT;
  cpy->elem_ty = TY_INT;
  cpy->struct_idx = lv->struct_idx;
  cpy->is_ref = lv->is_ref;
  cpy->is_global = lv->is_global;
  cpy->loc = lv->loc;
  Node *ad = new_node(ND_ADDR, cpy, NULL);
  ad->ty = TY_PTR;
  ad->elem_ty = TY_STRUCT;
  ad->struct_idx = lv->struct_idx;
  ad->loc = lv->loc;
  return ad;
}

                                                            
                                    
//@fn 1 540941413a789f694b0962822441b0e24b5a14a5b1971a7c2d33da0e02d072b7 #01432
static Node *sret_retbuf_addr(Parser *p, Node *call) {
  if (p->fn_retbuf_off <= 0)
    error("内部错误：struct 按值返回函数缺少隐藏返回缓冲槽（parse_funcdef 未分配）");
  Node *hb = new_var_node(p->fn_retbuf_off, false, TY_PTR, -1, TY_INT);
  hb->loc = call->loc;
  return hb;
}

                                                                     
                                 
                                                                         
                                                         
//@fn 1 4dbd9cb117fff9558aa79535f3e5a63ec918e0f038d64fc265f57808e482bc12 #01433
bool expr_is_dbl(Node *n) {
  if (!n) return false;
  switch (n->kind) {
    case ND_DBL: return true;
    case ND_I2D: return true;
                                                                          
                                                               
    case ND_VAR: return n->ty == TY_DOUBLE;
    case ND_APICALL: return n->ty == TY_DOUBLE;                                    
                                                            
                                                                 
    case ND_CALL: return n->ty == TY_DOUBLE;
    case ND_DEREF: return n->ty == TY_DOUBLE;                              
    case ND_ASSIGN: return expr_is_dbl(n->rhs) || n->ty == TY_DOUBLE;
                                                                        
    case ND_CAST: return n->ty == TY_DOUBLE;
                                                                 
                                                   
    case ND_TERN: return n->ty == TY_DOUBLE;
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV:
    case ND_NEG:
      return expr_is_dbl(n->lhs) || expr_is_dbl(n->rhs);
    default: return false;
  }
}
                
//@fn 1 b6c4007e104542ca932c14a52eac232fa2bd4dc05be19a14aa5789fc0b7f1686 #01434
static bool is_dbl_node(Node *n) { return expr_is_dbl(n); }             

                                                                                   
                                                   
                                                   
                                                          
//@fn 1 6b53f53584b50939258d16806d88b4582ce25ff24f52672cf0cc84b5cb0c3f5d #01435
bool expr_is_i64(Node *n) {
  if (!n) return false;
  switch (n->kind) {
    case ND_NUM64: return true;
    case ND_I2L: return true;
    case ND_U2L: return true;                                                       
                                                                 
                                                          
                                                
    case ND_VAR: return ty_is64(n->ty);
    case ND_CALL: return ty_is64(n->ty);                                   
                                                                             
                                                                                       
                                                                      
                                                             
    case ND_APICALL: return ty_is64(n->ty);
    case ND_DEREF: return ty_is64(n->ty);                           
    case ND_ASSIGN: return expr_is_i64(n->rhs) || ty_is64(n->ty);
                                                       
    case ND_CAST: return ty_is64(n->ty);
    case ND_TERN: return ty_is64(n->ty);
                                                             
                                                                            
                                                                     
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC:
      return expr_is_i64(n->lhs);
    case ND_NEG: case ND_BITNOT:
                                                    
      return ty_is64(n->ty) || expr_is_i64(n->lhs);
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV: case ND_MOD:
    case ND_BITAND: case ND_BITOR: case ND_BITXOR: case ND_SHL: case ND_SHR:
                                                               
                                                       
      return ty_is64(n->ty);
    default: return false;
  }
}

                                                                        
                                             
                                                    
                                                                                                
                                                          
//@fn 1 d55b847ee2ad2ff0ae2acc4a2e753e193f1b4cf21b7230b49b74326f7aa6be36 #01436
int expr_ty_of(Node *n) {
  if (!n) return TY_INT;
  switch (n->kind) {
    case ND_NUM: return TY_INT;
    case ND_NUM64: return TY_INT64;
    case ND_DBL: case ND_I2D: return TY_DOUBLE;
    case ND_I2L: return TY_INT64;
    case ND_U2L: return TY_INT64;                                             
    case ND_L2I: return TY_INT;
    case ND_STR: case ND_ADDR: case ND_NEW: case ND_FUNC_ADDR: return TY_PTR;
                                        
    case ND_VAR: case ND_DEREF: case ND_CALL: case ND_APICALL:
    case ND_CAST: case ND_TERN: return n->ty;
                                                        
    case ND_ASSIGN: return ty_uns(n->ty) ? n->ty : expr_ty_of(n->rhs);
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC:
      return n->ty == TY_INT ? expr_ty_of(n->lhs) : n->ty;                     
    case ND_NEG: case ND_BITNOT: case ND_BITAND: case ND_BITOR: case ND_BITXOR:
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV: case ND_MOD:
    case ND_SHL: case ND_SHR:
      return n->ty;                                                  
    default: return TY_INT;
  }
}
//@fn 1 533264031d27deb1c8095dae319c52adb12f88a3f0d7425c7cb702aeb8414326 #01437
bool expr_is_u64(Node *n) { return expr_ty_of(n) == TY_UINT64; }
//@fn 1 c61f055b280c9773ba176708174efc73ad1fbea0011ec6b9d9530ecb61e70c74 #01438
bool expr_is_u32(Node *n) { return expr_ty_of(n) == TY_UINT32; }
//@fn 1 f479d2cb9d07c4578ef8068f3a507199b0aac816aec91b0eac562867a28af881 #01439
bool expr_is_uns(Node *n) { return ty_uns(expr_ty_of(n)); }

                                             
                                                   
                                                             
//@fn 1 9ed867d0d84af1d81b75f6a746218eef2778d74e6baff2d969bbe3994c281b86 #01440
Node *expr_widen_i64(Node *n) {
  if (expr_is_i64(n)) return n;
  Node *c = new_node(ND_I2L, n, NULL);
  c->ty = TY_INT64;
  return c;
}
//@fn 1 80262924b254c4365c73e669f8a2d6811c76895716f7151776374588c736623d #01441
static Node *widen_i64(Node *n) { return expr_widen_i64(n); }

                                                           
                                                                  
                                                                           
                                                              
//@fn 1 38f896b744ddf8f7c7621629ec0b040c3f5e52664b6310cfafe385ddc06a410e #01442
Node *expr_widen_to64(Node *n, bool dst_uns) {
  (void)dst_uns;                                                 
  if (expr_is_i64(n)) return n;
  int st = expr_ty_of(n);
  if (ty_uns(st)) {                                         
    Node *c = new_node(ND_U2L, n, NULL);
    c->ty = TY_INT64;
    return c;
  }
  return expr_widen_i64(n);                                                
}

                                                          
                                                       
                                                                
static bool parse_is_addr_value(Node *n);

                                    
                                             
//@fn 1 91c9866ad71ea615f89d3b28ee0368e83c30bc4857ada4ce602bf0613d63b031 #01443
int ty_value_bytes(int ty) {
  switch (ty) {
    case TY_CHAR:  case TY_UINT8:  return 1;                              
    case TY_INT:   case TY_UINT32: return 4;                                                             
    case TY_INT64: case TY_UINT64: return 8;                                         
    case TY_DOUBLE: return 8;
    case TY_PTR: case TY_FUNCPTR: return 8;
    default: return 8;                                     
  }
}
                                                        
                                                 
//@fn 1 39baf44165ce0b2a8b41ee45876887d25aed818382e5c213d93036ca49b046fe #01444
int ty_arr_stride(int ty) { return ty_value_bytes(ty); }
                                                              
                                                               
                                                       
//@fn 1 6d54d990778838c8ee7acfde49ddc3e8a762aa59b19b77b72f990f4803ce5cd4 #01445
Node *expr_widen_dbl(Node *n) {
  if (expr_is_dbl(n)) return n;
  if (expr_is_i64(n))
    error("64 位整数（int_64/uint_64）不能隐式转 double（两者互转只走显式转型）——"
          "请先显式收窄再转，或改用整数值");
                                                                        
                                                
                                                                    
                                                                
  if (ty_uns(expr_ty_of(n)))
    error("无符号整数不能隐式转 double（要先写显式转型，如 (double)u）——"
          "或者改用整数值");
  Node *c = new_node(ND_I2D, n, NULL);
  c->ty = TY_DOUBLE;
  return c;
}
//@fn 1 6534c59497289d10a1cd48f6d1a43f4a400a1747c934b54e7067e51d2032de5b #01446
static Node *widen_dbl(Node *n) { return expr_widen_dbl(n); }
                                                                 
                                                
//@fn 1 b3f74bb87ab311f3ecfc87111edc17b7b2574bbc8de6f723d0d3ae61580d5b79 #01447
static Node *asgn_rhs(Node *lhs, Node *rhs, char *loc) {
  if (lhs->ty == TY_FUNCPTR) {
    Node *bad = NULL;
                                                                    
                                                           
    if (rhs->ty == TY_FUNCPTR && rhs->fn_sig != FN_SIG_NONE) {
                                           
    } else if (rhs->kind == ND_FUNC_ADDR) {
                                          
    } else if (rhs->kind == ND_DEREF && ty_value_bytes(rhs->ty) == 8) {
                                                      
                                                     
                                                               
    } else {
      bad = rhs;
    }
    if (bad)
      error_at(loc, "函数指针只能接「&函数名」、另一个函数指针、或 8 字节内存读（*(int_64 *)p）"
                    "（整数/普通指针/函数调用结果都接不了；C 里裸函数名会退化，FLINT 要求显式写 &）");
    return rhs;
  }
  if (rhs->ty == TY_FUNCPTR)
    error_at(loc, "函数指针不能赋给非函数指针变量（要存就声明成 int (*fp)(...)）");
                                                                      
                                                         
                                                                      
                                                                  
                                                      
                                                      
  if (ty_uns(lhs->ty) && expr_is_dbl(rhs))
    error_at(loc, "不能把 double 赋给 %s（只有显式转型能跨浮点/整数）——"
                  "请写 (%s)值，或改用整数值", ty_name(lhs->ty), ty_name(lhs->ty));
  if (ty_is64(lhs->ty))
    return parse_is_addr_value(rhs) ? rhs : expr_widen_to64(rhs, ty_uns(lhs->ty));
                                                      
  if (is_dbl_node(lhs)) {
    if (expr_is_i64(rhs))
      error_at(loc, "不能把 %s 赋给 double（两者互转只走显式转型）——"
                    "请先显式 (int)值 再赋，或把左值声明成 %s", ty_name(expr_ty_of(rhs)), ty_name(expr_ty_of(rhs)));
    return widen_dbl(rhs);
  }
  if (expr_is_i64(rhs))
    error_at(loc, "不能把 %s 赋给 %s（会静默截断高 32 位：值超出范围的部分丢掉）——"
                  "请显式写 (%s)值，或把左值声明成 %s",
                  ty_name(expr_ty_of(rhs)), ty_name(lhs->ty), ty_name(lhs->ty), ty_name(expr_ty_of(rhs)));
  if (is_dbl_node(rhs))
    error_at(loc, "不能把 double 赋给 int / 整数类型（此处是 %s，会静默截断小数）——"
                  "请显式写 (int)值，或把左值声明成 double", ty_name(lhs->ty));
  return rhs;
}

//@fn 1 0e8f3e3dcff21aa17a2d0d755c673d86918e0ffa21367db2740728359c8d8667 #01448
static Node *new_num(int val) {
  Node *n = calloc(1, sizeof(Node));
  n->kind = ND_NUM;
  n->val = val;
  n->fn_sig = FN_SIG_NONE;
  return n;
}

//@fn 1 cf4bcda38b7686d97286d00c8ad43ae68c53477ad4db1bb6b4c25471609579bb #01449
static Node *new_var_node(int offset, bool is_ref, int ty, int struct_idx, int elem_ty) {
  Node *n = calloc(1, sizeof(Node));
  n->kind = ND_VAR;
  n->offset = offset;
  n->is_ref = is_ref;
  n->ty = ty;
  n->struct_idx = struct_idx;
  n->elem_ty = elem_ty;                                 
  n->fn_sig = FN_SIG_NONE;                                  
  return n;
}

                                                                 
                                                                    
//@fn 1 82b5f8fee12c8b20ae21f1ca82e900634bfb9a99564b4b86594d61d6bbbc44de #01450
static Node *new_global_node(int gi, GlobalVar *g) {
                                                                                      
                                                 
  Node *n = new_var_node(gi, false, g->ty, g->struct_idx, g->elem_ty);
  n->is_global = true;
  n->fn_sig = g->fn_sig;                                      
  return n;
}

               
static Node *stmt(Parser *p);
static Node *expr(Parser *p);
static Node *assign(Parser *p);
                                                                    
static Node *i64_compound(Parser *p, Node *lv, NodeKind bin_kind, Node *rhs, char *loc);
static Node *ternary(Parser *p);                            
static Node *logor(Parser *p);
static Node *logand(Parser *p);
static Node *bitor(Parser *p);                 
static Node *bitxor(Parser *p);                 
static Node *bitand(Parser *p);                
static Node *equality(Parser *p);
static Node *relational(Parser *p);
static Node *shift(Parser *p);                     
static Node *add(Parser *p);
static Node *mul(Parser *p);
static Node *unary(Parser *p);
static Node *pow_expr(Parser *p);
static Node *postfix(Parser *p);
static Node *primary(Parser *p);
static Node *decl_list(Parser *p, int base_ty);                                          
static int find_func(Program *prog, Token *tok);                      
static int find_struct(Program *prog, Token *tok);                              
static int find_api(Program *prog, Token *tok);                              
static void parse_enumdef(Parser *p, Program *prog);                                       
                                              
static Node *print_stmt(Parser *p);
                                                              
static Node *try_stmt(Parser *p);
static int seg_print_kind(Parser *p, Token *s0, Node *n);
static Node *print_seg_call(Parser *p, Token *s0, Node *seg);
static int find_func_by_name(Program *prog, const char *name);
                                                                       
static bool is_str_call(Token *t);
static Node *str_parse_body(Parser *p, Node **cur);
static Node *str_put_call(Parser *p, Token *s0, Node *seg);
static void str_ctx_error(char *loc);
static void str_decl_init(Parser *p, Node **cur, Node *var, Token *name);             
static Node *str_assign_stmt(Parser *p);                                             
static Node *str_return_stmt(Parser *p);                                                       

                               
//@fn 1 00d537ec6800e778c7b023593a8d180e6db94da51aa8dc1e208364f341209233 #01451
static Node *block_of(Node *first) {
  return new_node(ND_BLOCK, NULL, first);
}

                                                         
                                                                    
                                                        
                                                                   
  
                                                                                
                                                         
//@fn 1 00aebb6e17a8dc04bfca41a498ff8722547dda0bb02b8f03dd874a8d7b330cc3 #01452
static Token *tok_next_if_punct(Token *t, char c) {                                   
  return is_punct(t, c) ? t->next : NULL;
}

                                                      
                                                             
//@fn 1 b75d5c7f256ec621014108e07e5055c2a3d001ed419a0c990316d125b73af312 #01453
static Token *parse_funcptr_decl(FuncSig *out, Token *t, int ret_ty, int ret_elem, int ret_struct,
                                 bool ret_void, Token **out_name, int *out_arr_len) {
  memset(out, 0, sizeof(*out));
  if (out_arr_len) *out_arr_len = 0;
  out->ret_void = ret_void;
  out->ret_ty = ret_void ? TY_INT : ret_ty;
  out->ret_elem = ret_elem;
  out->ret_struct = ret_struct;
                                                                             
                                                                      
                                                                               
                                              
  if (out->ret_ty != TY_PTR) { out->ret_elem = TY_INT; out->ret_struct = -1; }
  for (int i = 0; i < FUNC_MAX_ARGS; i++) out->param_sig[i] = FN_SIG_NONE;

  if (!is_punct(t, '('))
    error_at(t->loc, "内部错误：函数指针声明符应以 '(' 开头");
  t = t->next;                                                
  if (!is_punct(t, '*'))
    error_at(t->loc, "函数指针声明要写成「(*名字)(参数表)」：int (*fp)(int)");
  t = t->next;                                                
  Token *name = t;
  if (name->kind != TK_IDENT || is_keyword(name))
    error_at(name->loc, "函数指针声明需要变量名：int (*fp)(int)");
  t = t->next;
                                                        
                                                                    
                                                                  
                                                               
                                                       
  int arr_len = 0;
  if (is_punct(t, '[')) {
    t = t->next;
    if (t->kind != TK_NUM)
      error_at(t->loc, "函数指针数组的长度须为数字常量（不支持省略长度 `(*ops[])`，也不是变量/表达式）");
    arr_len = t->val;
    if (arr_len <= 0)
      error_at(t->loc, "函数指针数组长度须为正数（这里写了 %d）", arr_len);
    t = t->next;
    if (!is_punct(t, ']'))
      error_at(t->loc, "函数指针数组长度缺少 ']'（写法：int (*ops[2])(int, int)）");
    t = t->next;
    if (is_punct(t, '['))
      error_at(t->loc, "多维函数指针数组暂不支持（v2.6.0 边界：只开一维 `(*ops[N])(...)`）");
  }
  if (!is_punct(t, ')'))
    error_at(t->loc, "函数指针声明缺少 ')'（要写成 (*名字) 或 (*名字[N])）");
  t = t->next;
  if (!is_punct(t, '('))
    error_at(t->loc, "函数指针声明缺少参数表：int (*fp)(int)");
  t = t->next;

  int n = 0;
  if (is_punct(t, ')')) {
    t = t->next;                                                                           
  } else {
    for (;;) {
      if (n >= FUNC_MAX_ARGS)
        error_at(t->loc, "函数指针的参数上限 %d 个（前 4 个走 rcx/rdx/r8/r9，第 5 个起走栈参，v1.4.26）",
                 FUNC_MAX_ARGS);
      int pty = TY_INT;
      if (is_ident(t, "void")) {
        if (n == 0 && is_punct(t->next, ')')) { t = t->next; break; }                   
        error_at(t->loc, "void 只能单独写成「无参」：(void)");
      } else if (is_ident(t, "int")) { pty = TY_INT; t = t->next; }
      else if (is_ident(t, "int_64") || ty_uns(type_kw_of(t)))
        error_at(t->loc, "函数指针的签名里暂不支持 %s（v1.7.0 P0 边界：FuncSig.param_ty 还没有这一档）"
                         "——请改成 int 形参，或先用普通函数接住", ty_name(type_kw_of(t)));
      else if (is_ident(t, "char")) { pty = TY_CHAR; t = t->next; }
      else if (is_ident(t, "double")) { pty = TY_DOUBLE; t = t->next; }
      else if (is_ident(t, "struct")) {
        t = t->next;
        if (t->kind != TK_IDENT || is_keyword(t)) error_at(t->loc, "struct 后需跟类型名");
        t = t->next;
        pty = TY_STRUCT;
      } else {
        error_at(t->loc, "函数指针的参数类型需是 int / char / double / struct S *"
                         "（要收函数指针请先用变量承接：这类嵌套签名暂不支持）");
      }
      bool pp = tok_next_if_punct(t, '*') != NULL;
      if (pp) t = t->next;
      if (is_punct(t, '&'))
        error_at(t->loc, "函数指针的参数不支持引用（int&）——请写成指针");
      if (is_punct(t, '['))
        error_at(t->loc, "函数指针的参数不支持数组，请用指针");
      if (pty == TY_STRUCT && !pp)
        error_at(t->loc, "结构体参数要写成指针（struct S *p）");
      out->param_ty[n] = pp ? TY_PTR : pty;
      out->param_sig[n] = FN_SIG_NONE;
      n++;
      if (is_punct(t, ',')) { t = t->next; continue; }
      break;
    }
  }
  if (!is_punct(t, ')'))
    error_at(t->loc, "函数指针的参数表缺少 ')'");
  t = t->next;
  out->nargs = n;
  *out_name = name;
  if (out_arr_len) *out_arr_len = arr_len;
  return t;
}

                                                  
                                                                  
//@fn 1 16b943ba1d59a752681dc786ee59020bb676f5154d4f0530a573048aed26db23 #01454
static int add_sig_prog(Program *prog, FuncSig s) {
  if (prog->nsigs == prog->sigs_cap) {
    prog->sigs_cap = prog->sigs_cap ? prog->sigs_cap * 2 : 8;
    prog->sigs = realloc(prog->sigs, (size_t)prog->sigs_cap * sizeof(FuncSig));
    if (!prog->sigs) error("内存不足（函数指针签名表）");
  }
  prog->sigs[prog->nsigs] = s;
  return prog->nsigs++;
}
//@fn 1 de0b4f5b1306b7bd1a3c890df1f970a089a203c06971607674ef5110994b6003 #01455
static int add_sig(Parser *p, FuncSig s) { return add_sig_prog(p->prog, s); }

                                                                  
//@fn 1 3213f2454ee697c1123ce169c4a06076f4111954524324c3747ab0d3c53a6f05 #01456
static FuncSig sig_of_func(FuncDef *fn) {
  FuncSig s;
  memset(&s, 0, sizeof(s));
  s.ret_void = fn->ret_void;
  s.ret_ty = fn->ret_void ? TY_INT : fn->ret_ty;
  s.ret_elem = fn->ret_elem;
  s.ret_struct = fn->ret_struct;
  s.nargs = fn->nargs;
  for (int i = 0; i < 4; i++) {
    s.param_ty[i] = fn->param_ty[i];
    s.param_sig[i] = fn->param_sig[i];
  }
  if (s.ret_ty != TY_PTR) { s.ret_elem = TY_INT; s.ret_struct = -1; }                              
  return s;
}

                                
                                                           
                                                          
//@fn 1 e0a35ebedc4c4cd874f4622b2f9aa0168f1e2ff1b5596c3b47a6a0fb9df2f7af #01457
static bool sig_equal(Program *prog, FuncSig *a, FuncSig *b) {
  if (a->ret_void != b->ret_void || a->ret_ty != b->ret_ty) return false;
                                                     
                                
  if (a->ret_ty == TY_PTR
      && (a->ret_elem != b->ret_elem || a->ret_struct != b->ret_struct)) return false;
  if (a->nargs != b->nargs) return false;
  for (int i = 0; i < a->nargs; i++) {
    if (a->param_ty[i] != b->param_ty[i]) return false;
    if (a->param_ty[i] == TY_FUNCPTR
        && a->param_sig[i] != FN_SIG_NONE && b->param_sig[i] != FN_SIG_NONE
        && !sig_equal(prog, &prog->sigs[a->param_sig[i]], &prog->sigs[b->param_sig[i]]))
      return false;
  }
  return true;
}
//@fn 1 36e62a5a8095a48dea3407b3387f820ce0f8de243813400dc2fd7533bc9e85a6 #01458
static bool sig_equal_func(Program *prog, FuncSig *a, FuncDef *fn) {
  FuncSig b = sig_of_func(fn);
  return sig_equal(prog, a, &b);
}

                                                      
//@fn 1 19d5fd14fa50eb8c29c27094d3bf0756d20532218611794d05058db401761167 #01459
static const char *ty_name(int ty) {
  switch (ty) {
    case TY_INT: return "int";
    case TY_CHAR: return "char";
    case TY_DOUBLE: return "double";
    case TY_INT64: return "int_64";            
    case TY_UINT8: return "uint_8";            
    case TY_UINT32: return "uint_32";
    case TY_UINT64: return "uint_64";
    case TY_PTR: return "指针";
    case TY_STRUCT: return "struct";
    case TY_FUNCPTR: return "函数指针";
    default: return "?";
  }
}
                                                                
                                                   
                                                           
                                                
//@fn 1 c900c50e9b5045f6febf2110413db6c068e05446ac338ae52b0ec5968391cd85 #01460
static const char *ty_decl_str(char *buf, size_t cap, int ty, int elem_ty, int elem_ptr_ty,
                               int arr_len, int cols, int struct_idx, Program *prog) {
  char base[48];
  if (ty == TY_STRUCT || (ty == TY_PTR && struct_idx >= 0)) {
                                                                   
    if (struct_idx >= 0 && struct_idx < prog->nstructs && prog->structs[struct_idx].name)
      snprintf(base, sizeof(base), "struct %s", prog->structs[struct_idx].name);
    else
      snprintf(base, sizeof(base), "struct");
  } else if (ty == TY_ARR && elem_ty == TY_STRUCT && struct_idx >= 0) {
                                                                             
                                                                                  
                                     
    if (struct_idx >= 0 && struct_idx < prog->nstructs && prog->structs[struct_idx].name)
      snprintf(base, sizeof(base), "struct %s", prog->structs[struct_idx].name);
    else
      snprintf(base, sizeof(base), "struct");
  } else if (ty == TY_ARR && elem_ty == TY_PTR) {
                                                                    
                                                  
    snprintf(base, sizeof(base), "%s*", ty_name(elem_ptr_ty));
  } else if (ty == TY_PTR || ty == TY_ARR) {
    snprintf(base, sizeof(base), "%s", ty_name(elem_ty));
  } else if (ty == TY_FUNCPTR) {
    snprintf(base, sizeof(base), "int(*)()");                                    
  } else {
    snprintf(base, sizeof(base), "%s", ty_name(ty));
  }
  if (ty == TY_PTR)      snprintf(buf, cap, "%s*", base);
  else if (ty == TY_ARR && cols > 0) {
                                                       
                                                                               
                                                                     
                                               
    char tmp[128];
    int n = snprintf(tmp, sizeof(tmp), "%s[%d][%d]", base, arr_len > 0 ? arr_len : 0, cols);
    if (n < 0) n = 0;
    if ((size_t)n >= cap) n = (int)cap - 1;
    memcpy(buf, tmp, (size_t)n);
    buf[n] = '\0';
  }
  else if (ty == TY_ARR) snprintf(buf, cap, "%s[%d]", base, arr_len > 0 ? arr_len : 0);
                                                                   
                                                            
  else if (ty == TY_STRUCT && arr_len > 0) snprintf(buf, cap, "%s[%d]", base, arr_len);
  else                   snprintf(buf, cap, "%s", base);
  return buf;
}

//@fn 1 c1049b26fa03d02bd5f07eecd6a9de50dcaf158553a271989a594b886fdb979d #01461
static const char *sig_desc(Program *prog, int idx) {
  static char buf[160];
  if (idx == FN_SIG_NONE) return "(未知签名)";
  FuncSig *s = &prog->sigs[idx];
  int n = snprintf(buf, sizeof(buf), "%s(", s->ret_void ? "void" : ty_name(s->ret_ty));
  for (int i = 0; i < s->nargs && n < (int)sizeof(buf) - 16; i++)
    n += snprintf(buf + n, sizeof(buf) - (size_t)n, "%s%s", i ? ", " : "",
                  s->param_ty[i] == TY_FUNCPTR ? "函数指针" : ty_name(s->param_ty[i]));
  snprintf(buf + n, sizeof(buf) - (size_t)n, ")");
  return buf;
}

                                                            
                                              
//@fn 1 2f0b6bdf099989d2834186e3aa8f96dbac2f83bfcfcdd522f7803326a40203a5 #01462
static void funcptr_check_asgn(Program *prog, Node *lhs, Node *rhs, char *loc) {
  if (lhs->ty != TY_FUNCPTR || lhs->fn_sig == FN_SIG_NONE) return;
  if (rhs->kind == ND_FUNC_ADDR) {
    if (rhs->func_index < 0 || rhs->func_index >= prog->nfuncs) return;
    if (!sig_equal_func(prog, &prog->sigs[lhs->fn_sig], &prog->funcs[rhs->func_index]))
      error_at(loc, "函数指针签名不一致：'%s' 与左侧声明的 %s 不是同一套签名",
               prog->funcs[rhs->func_index].name, sig_desc(prog, lhs->fn_sig));
  } else if (rhs->ty == TY_FUNCPTR && rhs->fn_sig != FN_SIG_NONE) {
                                           
    if (!sig_equal(prog, &prog->sigs[lhs->fn_sig], &prog->sigs[rhs->fn_sig]))
      error_at(loc, "函数指针签名不一致：右侧的函数指针与左侧声明的 %s 不是同一套签名",
               sig_desc(prog, lhs->fn_sig));
  }
}


                                                  
                                                               
                                                               
//@fn 1 1957da3ab5845fd0e83e84cdd226cb02142f973c1dae2176773e58159c37cdee #01463
static Node *fp_arr_elem_lhs(LVar *v, int idx, int sig, char *loc) {
  Node *base = new_var_node(v->offset, false, TY_ARR, -1, TY_FUNCPTR);
  Node *scaled = new_node(ND_MUL, new_num(idx), new_num(ty_arr_stride(TY_FUNCPTR)));
  Node *addr = new_node(ND_ADD, base, scaled);
  Node *lhs = new_node(ND_DEREF, addr, NULL);
  lhs->ty = TY_FUNCPTR;
  lhs->fn_sig = sig;
  lhs->loc = loc;
  return lhs;
}

                                       
                                                           
                                                  
                                                   
                                                    
//@fn 1 a83ae69722cb277565ef411061096151495d7f070944eacd484329229c8815c6 #01464
static Node *fp_arr_init_one(Parser *p, int sig, Token *arr_tok) {
  Token *t0 = p->tok;
  Node *init = NULL;
  if (t0->kind == TK_IDENT && !is_keyword(t0)
      && !find_lvar(p, t0) && find_func(p->prog, t0) >= 0
      && !(t0->next && is_punct(t0->next, '('))) {
    init = new_node(ND_FUNC_ADDR, NULL, NULL);
    init->func_index = find_func(p->prog, t0);
    init->loc = t0->loc;
    p->tok = t0->next;
  } else {
    init = expr(p);
  }
  if (init->kind == ND_FUNC_ADDR) {
    if (init->func_index < 0 || init->func_index >= p->prog->nfuncs)
      error_at(arr_tok->loc, "内部错误：函数地址下标越界（%d）", init->func_index);
    FuncDef *fn = &p->prog->funcs[init->func_index];
    if (!sig_equal_func(p->prog, &p->prog->sigs[sig], fn))
      error_at(init->loc ? init->loc : arr_tok->loc,
               "函数指针数组的元素签名不一致：'%s' 与数组元素声明的 %s 不是同一套签名",
               fn->name, sig_desc(p->prog, sig));
  } else if (init->ty == TY_FUNCPTR && init->fn_sig != FN_SIG_NONE) {
    if (!sig_equal(p->prog, &p->prog->sigs[sig], &p->prog->sigs[init->fn_sig]))
      error_at(init->loc ? init->loc : arr_tok->loc,
               "函数指针数组的元素签名不一致：右边这个函数指针与数组元素声明的 %s 不是同一套签名",
               sig_desc(p->prog, sig));
  } else {
    error_at(arr_tok->loc,
             "函数指针数组的初值只能是「&函数名」/ 裸函数名 / 函数指针变量"
             "（不能接整数、普通指针、函数调用结果）");
  }
  return init;
}

//@fn 1 87fe6eeb76c404b09949161eac4cfdade89b3ace442282e2fa34c9be50f5ccdd #01465
static Node *decl_funcptr_stmt(Parser *p, int ret_ty, int ret_elem, int ret_struct, bool ret_void) {
  FuncSig s;
  Token *name = NULL;
  int arr_len = 0;
  p->tok = parse_funcptr_decl(&s, p->tok, ret_ty, ret_elem, ret_struct, ret_void, &name, &arr_len);
  if (p->scope_nest != 0)
    error_at(name->loc, arr_len > 0
      ? "函数指针数组暂只支持函数顶层作用域声明（块/循环内 = v2.6.0 边界）"
      : "函数指针暂只支持函数顶层作用域声明（块/循环内 = v1.3.2 边界）");
  int sig = add_sig(p, s);
                                                                            
                                                                  
  if (arr_len > 0) {
    LVar *v = new_lvar(p, name, false, TY_ARR, arr_len, 0, -1, TY_FUNCPTR);
    v->fn_sig = sig;
    if (!consume(p, '=')) return block_of(NULL);
    if (!is_punct(p->tok, '{'))
      error_at(p->tok->loc, "函数指针数组的初始化必须写成 {&函数名, ...}（长度由声明给出，"
                            "不支持单个标量初值，也不支持省略长度）");
    p->tok = p->tok->next;           
    if (is_punct(p->tok, '}'))
      error_at(p->tok->loc, "函数指针数组初值不能是空 {}（每个元素都要给一个函数）");
    Node head = {0};
    Node *cur = &head;
    int idx = 0;
    for (;;) {
      if (idx >= arr_len)
        error_at(p->tok->loc, "函数指针数组初值元素比声明长度多（声明 %d 个）", arr_len);
      Node *val = fp_arr_init_one(p, sig, name);
      Node *lhs = fp_arr_elem_lhs(v, idx, sig, name->loc);
      Node *asgn = new_node(ND_ASSIGN, lhs, val);
      asgn->loc = name->loc;
      cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
      idx++;
      if (is_punct(p->tok, ',')) {
        p->tok = p->tok->next;
        if (is_punct(p->tok, '}')) break;           
        continue;
      }
      break;
    }
    if (idx != arr_len)
      error_at(name->loc, "函数指针数组初值需要正好 %d 个元素（这里给了 %d 个）——"
                          "不补零、不省略长度", arr_len, idx);
    skip(p, '}');
    return block_of(head.next);
  }
  LVar *v = new_lvar(p, name, false, TY_FUNCPTR, 0, 0, -1, TY_INT);
  v->fn_sig = sig;
  if (!consume(p, '=')) return block_of(NULL);
  Node *var = new_var_node(v->offset, false, TY_FUNCPTR, -1, TY_INT);
  var->fn_sig = sig;
  Node *init = expr(p);
                                                                 
  int rsig = FN_SIG_NONE;
  if (init->kind == ND_FUNC_ADDR) {
    FuncDef *fn = &p->prog->funcs[init->func_index];
    if (!sig_equal_func(p->prog, &p->prog->sigs[sig], fn))
      error_at(name->loc, "函数指针签名不一致：'%s' 的类型是 %s，而 '%.*s' 是另一套签名",
               fn->name, sig_desc(p->prog, sig), name->len, name->loc);
  } else if (init->ty == TY_FUNCPTR && init->fn_sig != FN_SIG_NONE) {
                                                      
    rsig = init->fn_sig;
    if (!sig_equal(p->prog, &p->prog->sigs[sig], &p->prog->sigs[rsig]))
      error_at(name->loc, "函数指针签名不一致：右边的函数指针与左边 '%.*s' 声明的 %s 不是同一套签名",
               name->len, name->loc, sig_desc(p->prog, sig));
  } else {
    error_at(name->loc, "函数指针只能由「&函数名」或另一个函数指针初始化"
                        "（不能接整数 / 普通指针 / 结构体字段 / 函数调用结果）");
  }
  Node *asgn = new_node(ND_ASSIGN, var, init);
  asgn->loc = name->loc;
  return block_of(new_node(ND_EXPR_STMT, asgn, NULL));
}

                                                                          
                                                         
                                                         
//@fn 1 c56ccbfdfa5b67f199e0e1705da0dc8085ceb60368924398f69bfa832a5e4369 #01466
static Node *parse_indirect_call_core(Parser *p, Node *target, int sig, Token *nm) {
  FuncSig *s = &p->prog->sigs[sig];
  skip(p, '(');
  Node *head = NULL;
  Node **cur = &head;
  int nargs = 0;
  if (!is_punct(p->tok, ')')) {
    for (;;) {
      if (nargs >= s->nargs)
        error_at(p->tok->loc, "实参个数超过这个函数指针的形参个数（%d 个）", s->nargs);
      Node *arg = assign(p);
      int pty = s->param_ty[nargs];
      bool by_addr = (pty == TY_PTR || pty == TY_STRUCT || pty == TY_FUNCPTR);
      if (!by_addr && pty == TY_DOUBLE) {
        arg = widen_dbl(arg);
      } else if (!by_addr && expr_is_dbl(arg)) {
        error_at(p->tok->loc, "这个形参是 int——double 实参请写 to_int(值) 显式转换（不静默截断小数）");
      }
      if (pty == TY_FUNCPTR) {
                                                      
        int want = s->param_sig[nargs];
                                                   
        if (arg->ty == TY_FUNCPTR && arg->fn_sig != FN_SIG_NONE) {
          if (want != FN_SIG_NONE
              && !sig_equal(p->prog, &p->prog->sigs[want], &p->prog->sigs[arg->fn_sig]))
            error_at(nm->loc, "实参的函数指针签名与该形参不一致（形参需要 %s）——"
                              "右边这个函数指针是另一套签名", sig_desc(p->prog, want));
        } else if (arg->kind == ND_FUNC_ADDR) {
          if (want != FN_SIG_NONE
              && !sig_equal_func(p->prog, &p->prog->sigs[want], &p->prog->funcs[arg->func_index]))
            error_at(nm->loc, "实参函数 '&%s' 的签名与该形参不一致（需要 %s）",
                     p->prog->funcs[arg->func_index].name, sig_desc(p->prog, want));
        } else {
          error_at(nm->loc, "这个形参收的是函数指针——请传「&函数名」或函数指针变量");
        }
      }
      *cur = arg;
      cur = &arg->next;
      nargs++;
      if (!consume(p, ',')) break;
    }
  }
  skip(p, ')');
  if (nargs != s->nargs)
    error_at(p->tok->loc, "这个函数指针需要 %d 个实参，这里只给了 %d 个", s->nargs, nargs);
  Node *call = new_node(ND_CALL, target, head);
  call->func_index = -1;                                               
  call->fn_sig = sig;
  call->nargs = nargs;
  call->is_void = s->ret_void;
  call->ty = s->ret_void ? TY_INT : s->ret_ty;
  call->elem_ty = s->ret_elem;
  call->struct_idx = s->ret_struct;
  call->loc = nm->loc;
                                                                 
                                                                    
                                                        
                                                       
                                                    
                                                                       
                                                                      
                                         
  if (target->kind != ND_VAR || target->is_global) {
    if (!p->scope)
      error_at(nm->loc, "内部错误：函数指针的间接调用出现在函数体外");
    if ((long long)p->next_offset + 8LL > 0x7FFFFFFFLL)
      error_at(nm->loc, "变量/数组/结构体总长过大（帧槽累计超 2GB 上限）");
    call->fp_tmp = p->next_offset;
    p->next_offset += 8;
    p->var_count += 1;
  }
  return call;
}

//@fn 1 f7b6d3ee3f7529d0eb91241e3538134a2c89dff208d1334ad3c417b9eba62849 #01467
static Node *parse_indirect_call(Parser *p, LVar *fp) {
  Token *nm = p->tok;
  Node *target = new_var_node(fp->offset, false, TY_FUNCPTR, -1, TY_INT);                         
  target->fn_sig = fp->fn_sig;
  p->tok = p->tok->next;                     
  return parse_indirect_call_core(p, target, fp->fn_sig, nm);
}

                                                          
                                                     
                                                         
                                                          
                                                  
                                                        
//@fn 1 504978411c178e1ed56e4e04b9b5a8c2a9733f5cd189211504a4bbe085282ac1 #01468
static bool subtree_has_new(Node *n) {
  if (!n) return false;
  if (n->kind == ND_NEW) return true;
  return subtree_has_new(n->lhs) || subtree_has_new(n->rhs) || subtree_has_new(n->els)
      || subtree_has_new(n->init) || subtree_has_new(n->cond) || subtree_has_new(n->inc)
      || subtree_has_new(n->next);
}

                                                
                                                                  
                                                
                                                                           

                                                          
                                                                             
                                                                   
                                                                  
                                                              
                                                    
                                                                        
//@fn 1 f88ea9c43d7931ecd7554bb2d9fe624176e590998eeb57c1aec1d29b50e57ff8 #01469
static Node *arr_init_elem_stmt(LVar *v, int idx, Node *val, char *loc) {
  Node *base = new_var_node(v->offset, false, TY_ARR, -1, v->elem_ty);
  Node *scaled = new_node(ND_MUL, new_num(idx), new_num(ty_arr_stride(v->elem_ty)));
  Node *addr = new_node(ND_ADD, base, scaled);
  Node *lhs = new_node(ND_DEREF, addr, NULL);
  lhs->ty = v->elem_ty;
  Node *rhs = asgn_rhs(lhs, val, loc);                                  
  Node *asgn = new_node(ND_ASSIGN, lhs, rhs);
  asgn->loc = loc;
  return new_node(ND_EXPR_STMT, asgn, NULL);
}
//@fn 1 fea99d6d3769b38373e7cdb912b2d8e2816221cca803633d19fb06cfb9902da7 #01470
static Node *decl_list(Parser *p, int base_ty) {                                       
  Node head = {0};
  Node *cur = &head;

  for (;;) {
                                                                             
                                                    
    if (is_punct(p->tok, '(') || (is_punct(p->tok, '*') && is_punct(p->tok->next, '('))) {
      bool ret_ptr = consume(p, '*');
      cur = cur->next = decl_funcptr_stmt(p, ret_ptr ? TY_PTR : base_ty,
                                          ret_ptr ? base_ty : TY_INT, -1, false);
      if (!consume(p, ',')) break;
      continue;
    }
    bool ref = consume(p, '&');
    bool ptr = consume(p, '*');
    if (ref && ptr)
      error_at(p->tok->loc, "引用与指针不能组合（v0.7 单修饰符）");
                                                       
    bool is_uni = consume_ident(p, "own");
    bool is_sh = !is_uni && consume_ident(p, "share");
    if ((is_uni || is_sh) && !ptr)
      error_at(p->tok->loc, "'own'/'share' 只能修饰指针（int *own/share p = new int;）");
    Token *name = p->tok;
    if (name->kind != TK_IDENT) error_at(name->loc, "声明后需跟变量名");
    if (is_keyword(name)) error_at(name->loc, "'%.*s' 不能作变量名", name->len, name->loc);
    p->tok = p->tok->next;

                                                                  
    int elem = base_ty;
    int ty = ptr ? TY_PTR : base_ty;
    int arr_len = 0;
    int cols = 0;                                                 
    bool is_ptr_arr = false;                                                         
    if (is_punct(p->tok, '[')) {                                                  
                                                                               
                                                               
                                            
                                                    
      if (ref)
        error_at(p->tok->loc, "数组暂不能与 &/* 组合（v0.7 单修饰符）");
      p->tok = p->tok->next;
                                                               
      Token *len_tok = p->tok;
      long long lenv = 0;
      if (!parse_const_int(p, &lenv))
        error_at(len_tok->loc, "数组长度须为数字常量（字面量 / enum 常量 / 常量表达式）"
                               "——变量、函数调用、运行期量都不行（帧槽在 parse 期就得算死）");
      if (lenv <= 0) error_at(len_tok->loc, "数组长度须为正数（得到 %lld）", lenv);
      if (lenv > 2147483647LL)
        error_at(len_tok->loc, "数组长度过大（%lld；上限 2147483647）", lenv);
      arr_len = (int)lenv;
      skip(p, ']');
      ty = TY_ARR;
      if (ptr) {
        is_ptr_arr = true;
        elem = TY_PTR;                                                    
        if (is_punct(p->tok, '['))
          error_at(p->tok->loc, "指针数组暂不支持二维（v2.12 边界：只开一维 char *a[N] / int *a[N]）");
      } else {
                                                                             
                                                                      
                                                               
                                                       
      if (is_punct(p->tok, '[')) {
        if (base_ty != TY_INT)
          error_at(p->tok->loc, "二维数组暂只支持 int（%s 不做——char/double 的整块布局还没定）",
                   ty_name(base_ty));
        p->tok = p->tok->next;
                                     
        Token *col_tok = p->tok;
        long long colv = 0;
        if (!parse_const_int(p, &colv))
          error_at(col_tok->loc, "二维数组的列数须为数字常量（字面量 / enum 常量 / 常量表达式）"
                                 "——变量、函数调用、运行期量都不行（帧槽在 parse 期就得算死）");
        if (colv <= 0) error_at(col_tok->loc, "二维数组的列数须为正数（得到 %lld）", colv);
        if (colv > 2147483647LL)
          error_at(col_tok->loc, "二维数组的列数过大（%lld；上限 2147483647）", colv);
        cols = (int)colv;
        skip(p, ']');
        if (is_punct(p->tok, '['))
          error_at(p->tok->loc, "三维数组暂不支持（只开二维 int m[行][列]）");
      }
      }                     
    }
                                                                          
    if (ref && ty_is8(base_ty))
      error_at(name->loc, "%s 引用暂不支持（可用 %s* 指针或 &c 取址）", ty_name(base_ty), ty_name(base_ty));
                                                                         
                                                                  
    if (ref && ty_is64(base_ty))
      error_at(name->loc, "%s 引用暂不支持（引用读是 32 位解引用，会静默截断）——"
                          "请用 %s *p = &x; 显式指针", ty_name(base_ty), ty_name(base_ty));
    if ((is_uni || is_sh) && ty_is8(base_ty))
      error_at(name->loc, "'own'/'share' 只能修饰 int*（%s 无堆所有权语义）", ty_name(base_ty));
    LVar *v = new_lvar(p, name, ref, ty, arr_len, cols, -1, elem);
    if (is_ptr_arr) v->elem_ptr_ty = base_ty;                                            
    bool had_init = ref;                                           
    if (is_uni || is_sh) {
      if (p->scope_nest != 0)
        error_at(name->loc, "own/share 指针暂只支持函数顶层作用域声明（块/循环内 = 已知边界 v0.9）");
      if (is_uni) v->is_own = true;
      else v->is_share = true;
    }

    if (ref) {
                                                    
      if (!consume(p, '='))
        error_at(name->loc, "引用必须初始化（int &r = x;）");
      Node *init = expr(p);
      if (init->kind != ND_VAR)
        error_at(p->tok->loc, "引用只能绑定变量（int &r = x; / double &r = d;）");
                                                       
      if (base_ty == TY_DOUBLE && init->ty != TY_DOUBLE)
        error_at(name->loc, "double 引用只能绑定 double 变量（int 槽只有 4 字节 → 按 double 读 8 字节会读到别的位型）");
      if (base_ty != TY_DOUBLE && init->ty == TY_DOUBLE)
        error_at(name->loc, "int 引用不能绑定 double 变量（会静默按 32 位读错值）——请写 double &r = 那个变量;");
                                                                       
      Node *bind = new_node(ND_REF_BIND, new_var_node(v->offset, true, base_ty, -1, base_ty), init);
      cur = cur->next = new_node(ND_EXPR_STMT, bind, NULL);
    } else if (ty == TY_ARR) {
                                                                                  
                                                                     
                                                                 
                                          
                                                                  
                                                                  
                                               
      if (consume(p, '=')) {
                                                             
        if (base_ty != TY_INT && !is_ptr_arr)
          error_at(p->tok->loc, "数组暂不支持整体初始化（只开了局部 int 数组；%s 数组的整块布局未定）",
                   ty_name(base_ty));
        if (!is_punct(p->tok, '{'))
          error_at(p->tok->loc, is_ptr_arr
                   ? "指针数组整体初始化必须写成 {\"串\", &x, ...}（数组没有标量初值语义）"
                   : "int 数组整体初始化必须写成 {v0, v1, ...}（数组没有标量初值语义）");
        int nelem = (cols > 0) ? arr_len * cols : arr_len;                        
        p->tok = p->tok->next;                                         
        if (is_punct(p->tok, '}'))
          error_at(p->tok->loc, "数组初值不能是空 {}（至少写一个元素；全零请写 {0}）");
        int idx = 0;
        for (;;) {
          if (idx >= nelem)
            error_at(p->tok->loc, "数组初值元素比声明长度多（声明 %d 个）", nelem);
          Node *val = expr(p);
          cur = cur->next = arr_init_elem_stmt(v, idx, val, name->loc);
          idx = idx + 1;
          if (is_punct(p->tok, ',')) {
            p->tok = p->tok->next;
            if (is_punct(p->tok, '}')) break;                          
            continue;
          }
          break;
        }
        skip(p, '}');
        for (; idx < nelem; idx++)                                              
          cur = cur->next = arr_init_elem_stmt(v, idx, new_num(0), name->loc);
        had_init = true;
      }
    } else if (v->is_own) {
                                           
      if (!consume(p, '='))
        error_at(name->loc, "own 指针必须由 new 初始化（int *own p = new int;）");
      Node *init = expr(p);
      if (init->kind != ND_NEW)
        error_at(name->loc, "own 指针只能由 new 初始化（独占所有权，禁止拷贝）");
      Node *var = new_var_node(v->offset, false, v->ty, v->struct_idx, v->elem_ty);
      var->is_own = true;                     
      Node *asgn = new_node(ND_ASSIGN, var, init);
      cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
    } else if (v->is_share) {
                                                               
      if (!consume(p, '='))
        error_at(name->loc, "share 指针必须初始化（int *share p = new int; 或 = share 变量）");
      Node *init = expr(p);
      Node *var = new_var_node(v->offset, false, v->ty, v->struct_idx, v->elem_ty);
      var->is_share = true;                     
      if (init->kind == ND_NEW) {
        Node *asgn = new_node(ND_ASSIGN, var, init);
        cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
      } else if (init->kind == ND_VAR && init->is_share) {
                                            
        Node *acq = new_node(ND_SHARED_ACQUIRE, var, init);
        cur = cur->next = new_node(ND_EXPR_STMT, acq, NULL);
      } else {
        error_at(name->loc, "share 指针只能由 new 或 share 变量初始化（拷贝需共享所有权）");
      }
    } else if ((had_init = consume(p, '='))) {
      Node *var = new_var_node(v->offset, false, v->ty, v->struct_idx, v->elem_ty);
      if (ty == TY_PTR && is_str_call(p->tok)) {
                                                                            
        str_decl_init(p, &cur, var, name);
      } else {
        Node *init = expr(p);
        if (init->kind == ND_VAR && (init->is_own || init->is_share))
          error_at(name->loc, "own/share 指针不能拷贝给裸指针（请用 int *own/share q = p; 声明接管）");
        if (flint_safe_mode && subtree_has_new(init))
          error_at(name->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（裸指针持有会泄漏）");
                                                                    
                                                              
                                                                       
                                                         
        init = asgn_rhs(var, init, name->loc);
        Node *asgn = new_node(ND_ASSIGN, var, init);
        asgn->loc = name->loc;                                     
        cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
      }
    }
                                                          
                                                      
    if (!had_init && (ty_isint(ty) || ty == TY_DOUBLE
                      || ty == TY_PTR || ty == TY_FUNCPTR))
      v->no_init = true;
    if (!consume(p, ',')) break;
  }
  return block_of(head.next);                   
}

           
                                                                     
                                                      
                                              
static Node *stmt_inner(Parser *p);

//@fn 1 980f8afb0f6d8b04f853c424d1da0940cec84848dd8e279d77c4d87a3cce445f #01471
static Node *stmt(Parser *p) {
  char *saved = g_stmt_loc;
  g_stmt_loc = p->tok ? p->tok->loc : NULL;
                                                                               
                                             
                                                                     
                                           
  p->depth = p->depth + 1;
  if (p->depth > PARSE_MAX_DEPTH)
    error_at(p->tok->loc, "嵌套过深（上限 %d 层）：括号或语句块套得太深，请拆成变量/函数", PARSE_MAX_DEPTH);
  Node *n = stmt_inner(p);
  p->depth = p->depth - 1;
  g_stmt_loc = saved;
  return n;
}

//@fn 1 a29cb0f46be406efc15d72a45b00f793b08de60e30eb654d19dc132b5010baf3 #01472
static Node *stmt_inner(Parser *p) {
  Node *node;

                                                 
  if (is_ident(p->tok, "return")) {
    p->tok = p->tok->next;
    if (consume(p, ';')) {
      if (p->fn_ret_struct >= 0)
        error_at(p->tok->loc, "struct 按值返回的函数必须 `return <同类型 struct 值>;`"
                              "（`return;` 只能用在 void 函数）");
      if (!p->fn_ret_void)
        error_at(p->tok->loc, "'return;' 只能用在 void 函数");
      return new_node(ND_RETURN, NULL, NULL);
    }
    if (p->fn_ret_void)
      error_at(p->tok->loc, "void 函数不能 return 表达式");
                                                                 
                                              
                                                                                      
                                                                          
                                                               
    if (p->fn_ret_struct >= 0) {
      Token *rt0 = p->tok;
      Node *e = expr(p);
      if (!e || e->ty != TY_STRUCT)
        error_at(rt0->loc, "struct 按值返回要求 return 的值是 struct %s 类型（这里给的是 %s）",
                 p->prog->structs[p->fn_ret_struct].name, ty_name(e ? expr_ty_of(e) : TY_INT));
      if (e->struct_idx != p->fn_ret_struct)
        error_at(rt0->loc, "struct 按值返回要求 return **同一个** struct 类型（本函数返回 struct %s，"
                           "这里给的是 struct %s）——不同类型布局不同，不能逐字节搬",
                 p->prog->structs[p->fn_ret_struct].name,
                 e->struct_idx >= 0 ? p->prog->structs[e->struct_idx].name : "?");
      if (e->kind == ND_CALL) {
        if (e->func_index < 0 || p->prog->funcs[e->func_index].ret_ty != TY_STRUCT)
          error_at(rt0->loc, "return 的调用结果不是**按值返回 struct** 的函数（只有 struct S f() 形态"
                             "能把返回值直接转交给调用者的缓冲）");
        sret_attach_arg(e, sret_retbuf_addr(p, e));
        skip(p, ';');
        return new_node(ND_RETURN, e, NULL);
      }
                                                         
                                                                    
                                                          
      if (e->kind != ND_VAR && e->kind != ND_ADD)
        error_at(rt0->loc, "struct 按值返回的 return 只支持「return <struct 变量/字段/数组元素>;」或"
                           "「return <同类型按值返回函数调用>;」——"
                           "`return (a = b);` / `return *sp;` / `return f().x;` 这类形态暂不支持，"
                           "请先赋给变量再 return");
      skip(p, ';');
      return new_node(ND_RETURN, e, NULL);
    }
                                                                 
    if (is_str_call(p->tok)) {
      if (p->fn_ret_ty != TY_PTR)
        error_at(p->tok->loc, "str([...]) 只在 ① 指针变量声明初始化（char *s = str([...]);）"
                              "② 赋值语句右值（s = str([...]);）③ **指针返回函数**的 return 值 —— 这 3 个位置可用；"
                              "本函数的返回类型不是 char*/int*（return str([...]) 不成立：那是地址，不是数值）");
      return str_return_stmt(p);
    }
    Token *rt0 = p->tok;
    Node *e = expr(p);
    if (flint_safe_mode && subtree_has_new(e))
      error_at(rt0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（return 直接泄漏）");
                                                                 
                                               
    if (e->kind == ND_VAR && (e->is_own || e->is_share))
      error_at(rt0->loc, e->is_own
        ? "own 指针不能作 return 值（出口自动释放 → 悬垂；所有权转移特性 = 已知边界）"
        : "share 指针不能作 return 值（引用计数随函数出口管理，caller 无 +1 → 悬垂；return 转移特性 = 已知边界）");
    skip(p, ';');
                                                                 
                                                            
    e = p->fn_ret_dbl ? expr_widen_dbl(e) : e;
                                                                    
                                                                            
                                                             
    if (!p->fn_ret_void && !p->fn_ret_dbl && e && expr_is_dbl(e))
      error_at(rt0->loc, "不能把 double 值 return 给 int 返回函数（会静默截断小数）——请显式写 to_int(值)，或把函数返回类型改成 double");
                                                             
                                              
    if (!p->fn_ret_void && ty_is64(p->fn_ret_ty) && e) {
      if (expr_is_dbl(e))
        error_at(rt0->loc, "不能把 double 值 return 给 %s 返回函数（两者互转只走显式转型）",
                 ty_name(p->fn_ret_ty));
      e = parse_is_addr_value(e) ? e : expr_widen_to64(e, ty_uns(p->fn_ret_ty));
    } else if (!p->fn_ret_void && e && expr_is_i64(e)) {
      error_at(rt0->loc, "不能把 %s 值 return 给 %s 返回函数（会静默截断高 32 位："
                         "值超出范围的部分丢掉）——"
                         "请显式转型，或把返回类型改成 %s",
                 ty_name(expr_ty_of(e)), ty_name(p->fn_ret_ty), ty_name(expr_ty_of(e)));
    }
    return new_node(ND_RETURN, e, NULL);
  }

                                                                 
                                                                
  if (is_ident(p->tok, "try") && p->tok->next && p->tok->next->kind == TK_IDENT
      && !is_keyword(p->tok->next)) {
    return try_stmt(p);
  }

                                                  
                                                        
  if (is_ident(p->tok, "print") && p->tok->next && is_punct(p->tok->next, '(')
      && p->tok->next->next && is_punct(p->tok->next->next, '[')) {
    return print_stmt(p);
  }

                                                 
                                                
                                                                          
                                                                        
  if (is_ident(p->tok, "break") || is_ident(p->tok, "continue")) {
    bool is_brk = is_ident(p->tok, "break");
    Token *kw = p->tok;
    if (is_keyword(kw))
      error_at(kw->loc, "'%.*s' 不能作变量名", kw->len, kw->loc);
    p->tok = p->tok->next;
    if (is_brk && p->loop_nest == 0 && p->switch_nest == 0)
      error_at(kw->loc, "break 只能用在循环（while / for）或 switch 里"
                        "（编译器不会替你猜跳哪里）");
    if (!is_brk && p->loop_nest == 0)
      error_at(kw->loc, p->switch_nest > 0
        ? "continue 在 switch 里没有意义（switch 不是循环——它跳的是外层循环，这里没有外层循环；"
          "要跳出 switch 用 break）"
        : "continue 只能用在循环里（while / for 内；编译器不会替你猜跳哪里）");
    skip(p, ';');
    return new_node(is_brk ? ND_BREAK : ND_CONTINUE, NULL, NULL);
  }

                                                                   
  if (is_ident(p->tok, "void") && is_punct(p->tok->next, '(')) {
    p->tok = p->tok->next;
    Node *d = decl_funcptr_stmt(p, TY_INT, TY_INT, -1, true);
    skip(p, ';');
    return block_of(d);
  }

                                                                        
                                                                 
                                                               
  if (type_kw_int(p->tok) >= 0) {
    int base = type_kw_int(p->tok);
    p->tok = p->tok->next;
    node = decl_list(p, base);
    skip(p, ';');
    return node;
  }

                                                                               
                       
  if (is_ident(p->tok, "double")) {
    p->tok = p->tok->next;
    node = decl_list(p, TY_DOUBLE);
    skip(p, ';');
    return node;
  }

                                             
  if (is_ident(p->tok, "struct")) {
    p->tok = p->tok->next;
    if (p->tok->kind != TK_IDENT || is_keyword(p->tok))
      error_at(p->tok->loc, "struct 后需跟类型名");
    int sidx = find_struct(p->prog, p->tok);
    if (sidx < 0)
      error_at(p->tok->loc, "未定义的结构体类型 '%.*s'（struct 须先定义后使用）", p->tok->len, p->tok->loc);
    p->tok = p->tok->next;
                                                                                       
                                                              
                                                  
    if (is_punct(p->tok, '*')) {
      p->tok = p->tok->next;
      Token *pn = p->tok;
      if (pn->kind != TK_IDENT || is_keyword(pn))
        error_at(pn->loc, "期望变量名（struct 指针请写 struct S *p;）");
      p->tok = p->tok->next;
      LVar *pv = new_lvar(p, pn, false, TY_PTR, 0, 0, sidx, TY_INT);
      Node *head = NULL;
      if (consume(p, '=')) {
        Token *eq = p->tok;
        Node *init = expr(p);
        if (!parse_is_addr_value(init))
          error_at(eq->loc, "struct 指针的初值必须是地址值（&变量 / &a[i] / 指针变量 / new / 字符串）——"
                            "T1 口径：地址值与 int 不能互相装");
        Node *vr = new_var_node(pv->offset, false, TY_PTR, sidx, TY_INT);
        head = new_node(ND_EXPR_STMT, new_node(ND_ASSIGN, vr, init), NULL);
      }
      skip(p, ';');
      return block_of(head);
    }
    Token *vn = p->tok;
    if (vn->kind != TK_IDENT || is_keyword(vn))
      error_at(vn->loc, "期望变量名");
                                                       
                                                                
                                                                       
                                                                  
    int sarr = 0;
    if (is_punct(p->tok->next, '[')) {
      p->tok = p->tok->next;         
      p->tok = p->tok->next;
                                                                    
      Token *slen_tok = p->tok;
      long long slenv = 0;
      if (!parse_const_int(p, &slenv))
        error_at(slen_tok->loc, "struct 数组长度须为数字常量（与 int a[N] 同口径；"
                                "字面量 / enum 常量 / 常量表达式）——变量、函数调用都不行");
      if (slenv <= 0) error_at(slen_tok->loc, "struct 数组长度须为正数（得到 %lld）", slenv);
      if (slenv > 2147483647LL)
        error_at(slen_tok->loc, "struct 数组长度过大（%lld；上限 2147483647）", slenv);
      sarr = (int)slenv;
      skip(p, ']');
    }
    LVar *sv = new_lvar(p, vn, false, TY_STRUCT, sarr, 0, sidx, TY_INT);          
    if (sarr > 0) {                                       
      if (consume(p, '='))
        error_at(p->tok->loc, "struct 数组暂不支持整体初始化（逐元素 a[i].字段 = 值）");
      skip(p, ';');
      return block_of(NULL);
    }
    p->tok = p->tok->next;
                                                                                
                             
                                                          
                                                                 
                                                                           
    Node *init_stmt = NULL;
    if (consume(p, '=')) {
      char *eq_loc = p->tok->loc;                    
      Node *dst = new_var_node(sv->offset, false, TY_STRUCT, sidx, TY_INT);
      dst->loc = vn->loc;
      if (is_punct(p->tok, '{')) {
        Token *lb = p->tok;
        p->tok = p->tok->next;           
        if (is_punct(p->tok, '}'))
          error_at(lb->loc, "空初始化列表 {} 不接受——C 的 {0} 才表示「全字段清零」，请写 {0}");
        if (p->tok->kind != TK_NUM || p->tok->val != 0)
          error_at(p->tok->loc, "结构体整体初始化只支持 {0}（全字段清零）——"
                                "{v0, v1, ...} 这种通用初始化列表暂不支持，请声明后逐字段赋值");
        p->tok = p->tok->next;         
        if (!is_punct(p->tok, '}'))
          error_at(p->tok->loc, "结构体整体初始化只支持**恰好一个 0** 的 {0}——"
                                "通用初始化列表暂不支持，请声明后逐字段赋值");
        p->tok = p->tok->next;           
        Node *z = new_node(ND_STRUCT_ZERO, dst, NULL);
        z->ty = TY_STRUCT;
        z->struct_idx = sidx;
        z->loc = eq_loc;
        init_stmt = new_node(ND_EXPR_STMT, z, NULL);
      } else {
        Node *src = assign(p);
        if (src->ty != TY_STRUCT)
          error_at(eq_loc, "结构体初始化右边必须是**同一个 struct 类型**的值（这里给的是 %s）——"
                           "全零请写 {0}；要搬字段请声明后逐字段赋值",
                   ty_name(expr_ty_of(src)));
        if (src->struct_idx != sidx)
          error_at(eq_loc, "结构体整体拷贝要求两边是**同一个 struct 类型**"
                           "（不同 struct 的布局/字段不同，不能逐字节搬）——请逐字段赋值");
        Node *cp = new_node(ND_STRUCT_COPY, dst, src);
        cp->ty = TY_STRUCT;
        cp->struct_idx = sidx;
        cp->loc = eq_loc;
                                                         
                                                                           
        if (src->kind == ND_CALL) sret_attach_arg(src, sret_dst_addr(dst));
        init_stmt = new_node(ND_EXPR_STMT, cp, NULL);
      }
    }
    skip(p, ';');
    return block_of(init_stmt);
  }

                    
                                                             
  if (is_punct(p->tok, '{')) {
    p->tok = p->tok->next;
    scope_push(p);
    p->scope_nest++;
    Node head = {0};
    Node *cur = &head;
    while (!is_punct(p->tok, '}')) {
      if (p->tok->kind == TK_EOF) error_at(p->tok->loc, "块缺少右花括号 '}'");
      cur = cur->next = stmt(p);
    }
    p->scope_nest--;
    scope_pop(p);
    skip(p, '}');
    return block_of(head.next);
  }

                              
  if (is_ident(p->tok, "if")) {
    p->tok = p->tok->next;
    skip(p, '(');
    Token *cd0 = p->tok;
    Node *cond = expr(p);
    if (flint_safe_mode && subtree_has_new(cond))
      error_at(cd0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（条件里泄漏）");
    skip(p, ')');
    p->scope_nest++;
    Node *then = stmt(p);
    Node *els = NULL;
    if (is_ident(p->tok, "else")) {
      p->tok = p->tok->next;
      els = stmt(p);
    }
    p->scope_nest--;
    node = new_node(ND_IF, cond, then);
    node->els = els;
    return node;
  }

                      
  if (is_ident(p->tok, "while")) {
    p->tok = p->tok->next;
    skip(p, '(');
    Token *cd0 = p->tok;
    Node *cond = expr(p);
    if (flint_safe_mode && subtree_has_new(cond))
      error_at(cd0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（条件里泄漏）");
    skip(p, ')');
    p->scope_nest++;
    p->loop_nest++;                                          
    Node *body = stmt(p);
    p->loop_nest--;
    p->scope_nest--;
    return new_node(ND_WHILE, cond, body);
  }

                                                                 
  if (is_ident(p->tok, "for")) {
    p->tok = p->tok->next;
    skip(p, '(');
    scope_push(p);                                       
    p->scope_nest++;
    p->loop_nest++;                                                 

    Node *init = NULL;
    if (type_kw_int(p->tok) >= 0 && !is_ident(p->tok, "double")) {
      int fbase = type_kw_int(p->tok);                                          
      p->tok = p->tok->next;
      init = decl_list(p, fbase);                             
    } else if (!is_punct(p->tok, ';')) {
      Token *i0 = p->tok;
      Node *ie = expr(p);
      if (flint_safe_mode && subtree_has_new(ie))
        error_at(i0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（for 初始化泄漏）");
      init = new_node(ND_EXPR_STMT, ie, NULL);
    }
    skip(p, ';');

    Node *cond = NULL;
    if (!is_punct(p->tok, ';')) {
      Token *c0 = p->tok;
      Node *ce = expr(p);
      if (flint_safe_mode && subtree_has_new(ce))
        error_at(c0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（for 条件泄漏）");
      cond = ce;
    }
    skip(p, ';');

    Node *inc = NULL;
    if (!is_punct(p->tok, ')')) {
      Token *n0 = p->tok;
      Node *ne = expr(p);
      if (flint_safe_mode && subtree_has_new(ne))
        error_at(n0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（for 增量泄漏）");
      inc = new_node(ND_EXPR_STMT, ne, NULL);
    }
    skip(p, ')');

    Node *body = stmt(p);                             
    p->loop_nest--;                                          
    p->scope_nest--;
    scope_pop(p);                          

    Node *f = new_node(ND_FOR, NULL, body);
    f->init = init;
    f->cond = cond;
    f->inc = inc;
    return f;
  }

                                                            
                            
                                                                         
                                                                       
                                                         
                                                       
                                                                     
                                                                            
  if (is_ident(p->tok, "switch")) {
    Token *sw0 = p->tok;
    p->tok = p->tok->next;
    skip(p, '(');
    Token *cd0 = p->tok;
    Node *cond = expr(p);
    if (flint_safe_mode && subtree_has_new(cond))
      error_at(cd0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（switch 条件里泄漏）");
    if (is_dbl_node(cond))
      error_at(cd0->loc, "switch 的条件不支持 double（相等比较要按位型，浮点不行）——"
                         "请用整数，或先 to_int(值)（注意那是截断取整）");
                                                               
                                                                 
    if (expr_is_i64(cond))
      error_at(cd0->loc, "switch 的条件暂不支持 64 位整数（int_64/uint_64；v1.7.0 P0 边界：跳转表是 32 位比较）——"
                         "请先显式收窄，或改写成 if/else 链");
    skip(p, ')');
    skip(p, '{');
    scope_push(p);
    p->scope_nest++;
    p->switch_nest++;
    Node head = {0};
    Node *cur = &head;
    bool seen_case = false, seen_default = false;
    int case_vals[64];
    int ncase = 0;
    while (!is_punct(p->tok, '}')) {
      if (p->tok->kind == TK_EOF)
        error_at(p->tok->loc, "switch 缺少右花括号 '}'");
      if (is_ident(p->tok, "case") || is_ident(p->tok, "default")) {
        bool is_def = is_ident(p->tok, "default");
        Token *kw = p->tok;
        p->tok = p->tok->next;
        int v = 0;
        if (is_def) {
          if (seen_default)
            error_at(kw->loc, "switch 里只能有一个 default");
          seen_default = true;
        } else {
          bool neg = false;
          if (is_punct(p->tok, '-')) { neg = true; p->tok = p->tok->next; }
          else if (is_punct(p->tok, '+')) p->tok = p->tok->next;
                                                              
                                                                     
          long long cv = 0;
          bool got = false;
          if (p->tok->kind == TK_NUM) {
            cv = p->tok->val;
            p->tok = p->tok->next;
            got = true;
          } else if (p->tok->kind == TK_IDENT) {
            int ei = find_enum(p->prog, p->tok);
            if (ei >= 0) {
              cv = p->prog->enums[ei].value;
              p->tok = p->tok->next;
              got = true;
            }
          }
          if (!got)
            error_at(p->tok->loc, "case 标签必须是整型常量（case 3: / case -1: / case 'a': / case 枚举常量:）"
                                  "——变量、函数调用、case 1 + 1 这类表达式都不行（switch 要在编译期排跳转表）");
          v = neg ? -(int)cv : (int)cv;
          for (int i = 0; i < ncase; i++)
            if (case_vals[i] == v)
              error_at(kw->loc, "case 常量 %d 重复（同一个值写两次，先写的那段永远不会被选中）", v);
          if (ncase >= 64)
            error_at(kw->loc, "switch 的 case 分支上限 64（v1.3.1 边界）");
          case_vals[ncase++] = v;
        }
        if (!is_punct(p->tok, ':'))
          error_at(p->tok->loc, "case/default 标签后应为 ':'——case 只能跟一个**整型常量**"
                                "（case 1 + 1: / case n: 这类都不行，编译期要按常量发比较指令）");
        p->tok = p->tok->next;
        Node *c = new_node(ND_CASE, NULL, NULL);
        c->val = v;
        c->is_default = is_def;
        cur = cur->next = c;
        seen_case = true;
        continue;
      }
      if (!seen_case)
        error_at(p->tok->loc, "switch 里 case/default 之前的语句永远执行不到——"
                              "编译器不替你猜它属于哪一段（请把它移到某个 case 之后）");
      cur = cur->next = stmt(p);
    }
    p->switch_nest--;
    p->scope_nest--;
    scope_pop(p);
    skip(p, '}');
    (void)sw0;                                                         
    return new_node(ND_SWITCH, cond, head.next);
  }

                                                                 
                                                              
                                            
  if (p->tok->kind == TK_IDENT && is_punct(p->tok->next, '=')
      && is_str_call(p->tok->next->next))
    return str_assign_stmt(p);

          
  {
    Token *e0 = p->tok;
    Node *e = expr(p);
    if (flint_safe_mode && subtree_has_new(e))
      error_at(e0->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（此处丢弃会泄漏）");
    node = new_node(ND_EXPR_STMT, e, NULL);
  }
  skip(p, ';');
  return node;
}

              
//@fn 1 a4a253b30d701e92bbfd2dc1cf171e933bdf88374ae7369bfa831106efbfed73 #01473
static Node *expr(Parser *p) { return assign(p); }

                                              
//@fn 1 bf1226f05fee87ea3e1e334a4f74a35f20128d59637458a73c9f65fd2e829b1e #01474
static bool is_lvalue(Node *n) {
  if (n->kind == ND_DEREF) return true;
  if (n->kind == ND_VAR) return n->ty != TY_ARR && n->ty != TY_STRUCT;                 
  return false;
}

                                                                 
                                                
//@fn 1 b232bbce8beb07564c5beaaedc7d1c0963a6d8559112da41ff76ef092e719e84 #01475
static void check_field_incr(Parser *p, Node *lv) {
                                                                 
  if (lv->ty == TY_FUNCPTR)
    error_at(p->tok->loc, "函数指针不支持 ++/--/复合赋值（代码地址不能参与整数运算）");
  if (lv->kind == ND_DEREF && lv->ty == TY_PTR)
    error_at(p->tok->loc, "指针字段暂不支持 ++/--/复合赋值（v0.9.2 边界；用 s.f = s.f ± n 整体赋值）");
}
                                                                               
                                                  
//@fn 1 1a880417b055c159a2ecbd6ccbc70bc0e6cf746c8a8c9414183507ae98ceb3f1 #01476
static void check_dbl_incr(Parser *p, Node *lv) {
  if (lv->ty == TY_DOUBLE)
    error_at(p->tok->loc, "double 的 ++/-- 暂不支持（请写 d += 1.0 或 d = d + 1.0）");
}

                                     
                                                                              
                                
                                                                        
                                                              
                                                                   
                                   
  
                                                                         
                                                         
typedef struct { bool is_addr; int elem; int sidx; } TernAddr;
//@fn 1 17bbeee5144021571a18ad1771a693306ee15dc0ce37657f0d3308f331c13f0c #01477
static void tern_addr_info(Node *n, TernAddr *out) {
  out->is_addr = false; out->elem = TY_INT; out->sidx = -1;
  if (!n) return;
  switch (n->kind) {
    case ND_STR: out->is_addr = true; out->elem = TY_CHAR; return;                    
    case ND_FUNC_ADDR: out->is_addr = true; out->elem = TY_INT; return;
    case ND_ADDR: {
      out->is_addr = true;
      Node *o = n->lhs;
      if (o && o->kind == ND_VAR) {
        out->elem = (o->ty == TY_ARR) ? o->elem_ty : o->ty;
        out->sidx = (o->ty == TY_STRUCT) ? o->struct_idx : -1;
      } else if (o && o->kind == ND_DEREF) {
        out->elem = o->ty; out->sidx = o->struct_idx;
      }
      return;
    }
    case ND_VAR:
      if (n->is_ref) {                                                    
        if (n->ty == TY_STRUCT) { out->is_addr = true; out->elem = TY_STRUCT; out->sidx = n->struct_idx; }
        return;
      }
      if (n->ty == TY_PTR || n->ty == TY_ARR || n->ty == TY_STRUCT) {
        out->is_addr = true;
                                                                                        
                                                                          
                                                     
        if (n->ty == TY_STRUCT) { out->elem = TY_STRUCT; out->sidx = n->struct_idx; }
        else { out->elem = n->elem_ty; out->sidx = (n->ty == TY_PTR) ? n->struct_idx : -1; }
      }
      return;
    case ND_DEREF: case ND_CALL: case ND_APICALL:
      if (n->ty == TY_PTR) { out->is_addr = true; out->elem = n->elem_ty; out->sidx = n->struct_idx; }
      return;
    case ND_NEW: out->is_addr = true; out->elem = TY_INT; return;
                                                               
                                 
    case ND_CAST:
      if (n->ty == TY_PTR) { out->is_addr = true; out->elem = n->elem_ty; out->sidx = n->struct_idx; }
      return;
    case ND_ASSIGN: tern_addr_info(n->rhs, out); return;                    
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC:
      tern_addr_info(n->lhs, out); return;
    case ND_ADD: {
      TernAddr l = {0}, r = {0};
      tern_addr_info(n->lhs, &l); tern_addr_info(n->rhs, &r);
      *out = l.is_addr ? l : r;
      return;
    }
    case ND_SUB: {
      TernAddr l = {0}, r = {0};
      tern_addr_info(n->lhs, &l); tern_addr_info(n->rhs, &r);
      if (l.is_addr && r.is_addr) return;                            
      *out = l.is_addr ? l : r;
      return;
    }
    default: return;
  }
}

                                                           
//@fn 1 4a9a9b8e356837dc7aaffba248172880e34f1d9af923b292e527131d35177940 #01478
static bool parse_is_addr_value(Node *n) {
  TernAddr t = {0};
  tern_addr_info(n, &t);
  return t.is_addr;
}

                                                                  
//@fn 1 d06ed25d8967603a280b8f29205b1d8e32fb434b0f21d609a6b0e00f8638a691 #01479
static Node *ternary(Parser *p) {
  Node *cond = logor(p);
  if (!is_punct(p->tok, '?')) return cond;
  Token *q0 = p->tok;
  p->tok = p->tok->next;
  Node *a = expr(p);
  if (!is_punct(p->tok, ':'))
    error_at(p->tok->loc, "三元 ?: 缺少 ':'（写法：条件 ? 真值 : 假值）");
  p->tok = p->tok->next;
  Node *b = ternary(p);                                
  if (flint_safe_mode && (subtree_has_new(a) || subtree_has_new(b)))
    error_at(q0->loc, "安全模式（-safe）：三元分支里的 new 必须由 own/share 接管（此处丢弃会泄漏）");
  TernAddr ta = {0}, tb = {0};
  tern_addr_info(a, &ta);
  tern_addr_info(b, &tb);
                                                     
                                                   
                                                                      
                                                 
  if (a->ty == TY_FUNCPTR || b->ty == TY_FUNCPTR)
    error_at(q0->loc, "三元的函数指针分支暂不支持（v1.3.2 边界：签名会被丢掉）——"
                      "请用 if/else 给函数指针变量赋值");
  if (ta.is_addr != tb.is_addr)
    error_at(q0->loc, "三元两分支类型不一致：一边是地址（指针/数组/&x/字符串），一边是整数——"
                      "请显式统一（如 to_int(值)，或先用指针变量承接地址）");
  Node *n = new_node(ND_TERN, cond, a);
  n->els = b;
  n->loc = q0->loc;
  if (ta.is_addr) {
    if (ta.elem != tb.elem || ta.sidx != tb.sidx)
      error_at(q0->loc, "三元两分支的指针指向类型不一致（如 int* 与 char*）——解引用宽度不同，编译器不替你猜");
    n->ty = TY_PTR; n->elem_ty = ta.elem; n->struct_idx = ta.sidx;
    return n;
  }
  if (is_dbl_node(a) || is_dbl_node(b)) {
    n->rhs = widen_dbl(a);                                                      
    n->els = widen_dbl(b);
    n->ty = TY_DOUBLE;
    return n;
  }
                                                            
                                                         
                                                                     
  int trt = usual_arith_ty(expr_ty_of(a), expr_ty_of(b));
  if (ty_is64(trt)) {
    n->rhs = expr_widen_to64(a, ty_uns(trt));
    n->els = expr_widen_to64(b, ty_uns(trt));
    n->ty = trt;
    return n;
  }
  n->ty = ty_isint(trt) ? trt : TY_INT;                                            
  return n;
}

                                                      
                                                                 
                                                                      
                                        
                                                                       
                                                     
                                                                        
                                              
//@fn 1 64af372e8e3bf731d9561d998b6611025bb57c00303fb0d5f7886d2c337a0a5d #01480
static void check_div_zero(Node *rhs, char *loc) {
  if (rhs == NULL) return;
  if (!((rhs->kind == ND_NUM && rhs->val == 0) || (rhs->kind == ND_NUM64 && rhs->lval == 0))) return;
  error_at(loc,
           "除数是字面量 0 —— 运行期是 #DE 除零异常（进程直接崩），编译器不替你放行。"
           "改成非零常量；确实要在运行期判断，就先 if (d != 0) 再除");
}

//@fn 1 5be12a44e74e7938f16d938dd45d4be15977de12b9a27d4abe5813e520477b4b #01481
static Node *assign(Parser *p) {
  Node *node = ternary(p);
                                                           
  struct { char *op; NodeKind kind; NodeKind bin; } compound[] = {
    { "+=", ND_ADD_ASSIGN, ND_ADD }, { "-=", ND_SUB_ASSIGN, ND_SUB },
    { "*=", ND_MUL_ASSIGN, ND_MUL }, { "/=", ND_DIV_ASSIGN, ND_DIV },
    { "%=", ND_MOD_ASSIGN, ND_MOD },
                   
    { "&=", ND_AND_ASSIGN, ND_BITAND }, { "|=", ND_OR_ASSIGN, ND_BITOR },
    { "^=", ND_XOR_ASSIGN, ND_BITXOR },
    { "<<=", ND_SHL_ASSIGN, ND_SHL }, { ">>=", ND_SHR_ASSIGN, ND_SHR },
  };
  for (int i = 0; i < 10; i++) {
    if (consume_str(p, compound[i].op)) {
                                                              
      if (node->kind == ND_VAR && node->ty == TY_STRUCT)
        error_at(p->tok->loc, "struct 不支持复合赋值（结构体只支持整体拷贝 b = a; 与 {0} 零初始化）");
      if (!is_lvalue(node))
        error_at(p->tok->loc, "赋值左边必须是变量或 *p/a[i]");
      if (node->kind == ND_VAR && (node->is_own || node->is_share))
        error_at(p->tok->loc, "own/share 指针不能复合赋值（所有权由声明初始化 + 出口自动释放管理）");
      check_field_incr(p, node);                                 
                                                                        
                                                                                 
                                                                     
                                                                         
                                                                        
                                                                    
                                                         
                                                                       
                                                      
                                                               
                                               
      if (expr_is_i64(node)) {
        char *op_loc = p->tok->loc;
        Node *crhs = assign(p);                            
        if (compound[i].bin == ND_DIV || compound[i].bin == ND_MOD) check_div_zero(crhs, op_loc);
        return i64_compound(p, node, compound[i].bin, crhs, p->tok->loc);
      }
                                                                        
                                                                
                                                 
      if (is_dbl_node(node)
          && !(compound[i].kind == ND_ADD_ASSIGN || compound[i].kind == ND_SUB_ASSIGN
            || compound[i].kind == ND_MUL_ASSIGN || compound[i].kind == ND_DIV_ASSIGN))
        error_at(p->tok->loc, "double 只支持 += -= *= /=（%%= 与位运算/移位是整数运算，请写 d = d * 2.0 这类形式）");
      Node *crhs = assign(p);
                                             
      if (compound[i].bin == ND_DIV || compound[i].bin == ND_MOD) check_div_zero(crhs, p->tok->loc);
                                                                            
                                                                            
                                                                        
                                           
      crhs = asgn_rhs(node, crhs, p->tok->loc);
      return new_node(compound[i].kind, node, crhs);       
    }
  }
  if (consume(p, '=')) {
                                                        
                                                                    
                                                        
    bool struct_var = (node->kind == ND_VAR && node->ty == TY_STRUCT);
    char *rhs_loc = p->tok->loc;
    if (!struct_var && !is_lvalue(node))
      error_at(p->tok->loc, "赋值左边必须是变量或 *p/a[i]");
    if (node->kind == ND_VAR && (node->is_own || node->is_share))
      error_at(p->tok->loc, "own/share 指针不能重新赋值（所有权由声明初始化 + 出口自动释放管理）");
                                                                    
                                                         
                                                          
    Node *rhs = assign(p);
    if (struct_var) {
      if (rhs->ty != TY_STRUCT)
        error_at(rhs_loc, "struct 整体赋值右边必须是**同一个 struct 类型**的值（这里给的是 %s）——"
                          "结构体没有整体值语义，只有同类型逐字节拷贝",
                 ty_name(expr_ty_of(rhs)));
      if (rhs->struct_idx != node->struct_idx)
        error_at(rhs_loc, "struct 整体赋值要求两边是**同一个 struct 类型**"
                          "（不同 struct 的布局/字段不同，不能逐字节搬）——请逐字段赋值");
      Node *cp = new_node(ND_STRUCT_COPY, node, rhs);
      cp->ty = TY_STRUCT;
      cp->struct_idx = node->struct_idx;
      cp->loc = rhs_loc;
                                                                 
      if (rhs->kind == ND_CALL) sret_attach_arg(rhs, sret_dst_addr(node));
      return cp;                                        
    }
    if (rhs->kind == ND_VAR && (rhs->is_own || rhs->is_share))
      error_at(p->tok->loc, "own/share 指针不能拷贝给其他变量（share 拷贝请用 int *share q = p; 初始化）");
    if (flint_safe_mode && subtree_has_new(rhs))
      error_at(p->tok->loc, "安全模式（-safe）：new 结果必须由 own/share 接管（裸指针持有会泄漏）");
    rhs = asgn_rhs(node, rhs, p->tok->loc);                                              
    funcptr_check_asgn(p->prog, node, rhs, p->tok->loc);                      
    node = new_node(ND_ASSIGN, node, rhs);
                                                              
    if (ty_uns(node->lhs->ty)) node->ty = node->lhs->ty;
    node->loc = p->tok->loc;                                               
  }
  return node;
}

                                                   
                                                          
//@fn 1 6ce253ebeb6e1fb739452d0377558dd58b5194bd7b1df2f4ef63179a8303febb #01482
static int int_promote(int t) { return ty_is8(t) ? TY_INT : t; }
                                                     
                                                                             
                                                                                 
                                                       
//@fn 1 71a5179563186e449df23fd733c3a12fe282a0fecebc08f822e878a40dc8ef2e #01483
static int usual_arith_ty(int a, int b) {
  if (a == TY_DOUBLE || b == TY_DOUBLE) return TY_DOUBLE;
  a = int_promote(a);
  b = int_promote(b);
  int ra = ty_rank(a), rb = ty_rank(b);
  if (ra == rb) {
    if (ty_uns(a)) return a;
    if (ty_uns(b)) return b;
    return a;
  }
  return ra > rb ? a : b;
}
//@fn 1 4f4b41d845e7f218a0da3f93a42adeda55df95fdd3ca07c6ab5f7f479566cf6a #01484
static bool kind_is_cmp(NodeKind k) {
  return k == ND_EQ || k == ND_NE || k == ND_LT || k == ND_LE || k == ND_GT || k == ND_GE;
}
//@fn 1 2864bf6e3f694f9284fb267129a322c66ebf3f6df6fb308a71e1c4ec4e867731 #01485
static bool kind_is_arith(NodeKind k) {
  return k == ND_ADD || k == ND_SUB || k == ND_MUL || k == ND_DIV;
}

                                                                 
           
                                                                  
                                         
                                                              
                                                       
                                                                            
                                                                 
                                                                       
                                                                                     
                                                 
                                                                               
                                             
                                                      
                                                        
#define FOLD_INT_MIN (-2147483647 - 1)

//@fn 1 9db82230d6b5a88cb475333e308504fcb457ed1776b77cf46d72d73e4fb52cab #01486
static int fold_shl32(int a, int b) {
  return (int)((uint32_t)a << (unsigned)(b & 31));                              
}
//@fn 1 4adeac10bdb7440f279ea4fdcc187ef21fe3b306fc53d2c01fba178ef2561e2a #01487
static int fold_sar32(int a, int b) {
  int c = b & 31;
  if (c == 0) return a;
  uint32_t u = (uint32_t)a;
  if (a >= 0) return (int)(u >> c);                                     
  return (int)((u >> c) | (~(uint32_t)0 << (32 - c)));                  
}

                                                           
//@fn 1 898548c8e8ddb2ebe080fe4422fe6ad2b69f419d29d649c16f217bd140c2c546 #01488
static bool fold_bin_const(NodeKind kind, Node *lhs, Node *rhs, int *out) {
  if (!lhs || !rhs || lhs->kind != ND_NUM || rhs->kind != ND_NUM) return false;
  int a = lhs->val, b = rhs->val;
  switch (kind) {
    case ND_ADD: *out = (int)((uint32_t)a + (uint32_t)b); return true;
    case ND_SUB: *out = (int)((uint32_t)a - (uint32_t)b); return true;
    case ND_MUL: *out = (int)((uint32_t)a * (uint32_t)b); return true;
    case ND_DIV:
      if (b == 0 || (a == FOLD_INT_MIN && b == -1)) return false;                     
      *out = (int)((long long)a / (long long)b);
      return true;
    case ND_MOD:
      if (b == 0 || (a == FOLD_INT_MIN && b == -1)) return false;
      *out = (int)((long long)a % (long long)b);
      return true;
    case ND_SHL: *out = fold_shl32(a, b); return true;
    case ND_SHR: *out = fold_sar32(a, b); return true;
    case ND_BITAND: *out = a & b; return true;
    case ND_BITOR:  *out = a | b; return true;
    case ND_BITXOR: *out = a ^ b; return true;
    case ND_EQ: *out = (a == b); return true;
    case ND_NE: *out = (a != b); return true;
    case ND_LT: *out = (a < b); return true;
    case ND_LE: *out = (a <= b); return true;
    case ND_GT: *out = (a > b); return true;
    case ND_GE: *out = (a >= b); return true;
                                                                  
    case ND_LOGAND: *out = (a != 0 && b != 0); return true;
    case ND_LOGOR:  *out = (a != 0 || b != 0); return true;
    default: return false;
  }
}
//@fn 1 dab719208a32b5fd71d0d03cbe516e78b10a2dba9179244ab07f72d2f60a12ae #01489
static bool fold_un_const(NodeKind kind, Node *operand, int *out) {
  if (!operand || operand->kind != ND_NUM) return false;
  switch (kind) {
    case ND_NEG:    *out = (int)(0u - (uint32_t)operand->val); return true;                     
    case ND_NOT:    *out = (operand->val == 0); return true;                                 
    case ND_BITNOT: *out = ~operand->val; return true;                                  
    default: return false;
  }
}

                                                     
                                                       
                                                      
                                     
//@fn 1 590367be9ae96adc16db90a0f05a7da04e22bcdadc9a7c78b02b3e4950bee8e3 #01490
static Node *mkbin(NodeKind kind, Node *lhs, Node *rhs) {
                                                       
  int fv;
  if (fold_bin_const(kind, lhs, rhs, &fv)) return new_num(fv);
  bool li = expr_is_i64(lhs), ri = expr_is_i64(rhs);
                                                             
                                                                      
  if ((li || ri) && (is_dbl_node(lhs) || is_dbl_node(rhs)))
    error("int_64/uint_64 与 double 不能混算（两者互转只走显式转型）——"
          "请先把一侧显式转成另一类（(int)… / (double)…）");
  int rt = usual_arith_ty(expr_ty_of(lhs), expr_ty_of(rhs));
  if (li || ri) {
                                                       
    lhs = expr_widen_to64(lhs, ty_uns(rt));
    rhs = expr_widen_to64(rhs, ty_uns(rt));
  } else if (is_dbl_node(lhs) || is_dbl_node(rhs)) {
    lhs = widen_dbl(lhs);
    rhs = widen_dbl(rhs);
  }
  Node *n = new_node(kind, lhs, rhs);
                                                                    
                                                  
                                                          
  if (kind_is_arith(kind)) {
    if (ty_isint(rt) || rt == TY_DOUBLE) n->ty = rt;
  } else if (kind_is_cmp(kind)) {
    if (ty_isint(rt)) n->elem_ty = rt;
  }
  return n;
}

                                
//@fn 1 5f98deaa6d74a3cf0fd7377c5bbe166edbcc04fb5a2b91c42f6de3de09ea621f #01491
static Node *logor(Parser *p) {
  Node *node = logand(p);
  while (consume_str(p, "||")) node = mkbin(ND_LOGOR, node, logand(p));
  return node;
}

                               
//@fn 1 caec0f0cb1cac95a7aba7b0249daca905e13af2ba7515b70dd3022df23ce945d #01492
static Node *logand(Parser *p) {
  Node *node = bitor(p);
  while (consume_str(p, "&&")) node = mkbin(ND_LOGAND, node, bitor(p));
  return node;
}

                                                
                                                      
//@fn 1 3ce0bd1c44583519073251ea35170ea77a5eeaaabeeff9e53b9af1fcd8f2e1d5 #01493
static Node *mkintbin(Parser *p, NodeKind kind, Node *lhs, Node *rhs) {
                                                     
  int fv;
  if (fold_bin_const(kind, lhs, rhs, &fv)) return new_num(fv);
  if (is_dbl_node(lhs) || is_dbl_node(rhs))
    error_at(p->tok->loc, "这个运算符不支持 double（位运算/移位/取模只对整数）");
  int rt = usual_arith_ty(expr_ty_of(lhs), expr_ty_of(rhs));
                                                          
                                                              
  if (kind == ND_SHL || kind == ND_SHR) rt = int_promote(expr_ty_of(lhs));
  if (expr_is_i64(lhs) || expr_is_i64(rhs)) {                                
    lhs = expr_widen_to64(lhs, ty_uns(rt));
    rhs = expr_widen_to64(rhs, ty_uns(rt));
  }
  Node *n = new_node(kind, lhs, rhs);
  if (ty_isint(rt)) n->ty = rt;                                       
  return n;
}

                                                                       
                                       
                                                                        
                                                                         
                                                                          
                                                                          
                                             
                                                       
                                                         
                                                                  
                                                        
//@fn 1 aa4813929531d2d4ea53461c5aa1f845a85360daee9dbfe68b4616e4fe27802a #01494
static Node *i64_compound(Parser *p, Node *lv, NodeKind bin_kind, Node *rhs, char *loc) {
  if (!p->scope)
    error_at(loc, "int_64 的复合赋值只能出现在函数体内（v1.7.0 P2 边界）");
                                                                    
  if ((long long)p->next_offset + 8LL > 0x7FFFFFFFLL)
    error_at(loc, "变量/数组/结构体总长过大（帧槽累计超 2GB 上限）");
  int slot = p->next_offset;
  p->next_offset += 8;
  p->var_count += 1;

                                     
                                                             
                                                   
  int lty = expr_ty_of(lv);
  if (!ty_isint(lty)) lty = lv->ty;                         
  Node *bind = new_node(ND_ASSIGN, new_var_node(slot, false, TY_PTR, -1, lty),
                        new_node(ND_ADDR, lv, NULL));
                                                       
  Node *old = new_node(ND_DEREF, bind, NULL);
  old->ty = lty;
  bool bitlike = (bin_kind == ND_BITAND || bin_kind == ND_BITOR || bin_kind == ND_BITXOR
               || bin_kind == ND_SHL || bin_kind == ND_SHR);
  Node *bin = bitlike ? mkintbin(p, bin_kind, old, rhs) : mkbin(bin_kind, old, rhs);
  Node *dst = new_node(ND_DEREF, new_var_node(slot, false, TY_PTR, -1, lty), NULL);
  dst->ty = lty;
  Node *out = new_node(ND_ASSIGN, dst, bin);
  out->ty = lty;                                            
  out->loc = loc;
  return out;
}

                               
//@fn 1 bc9d78adece3fa18bf8d2d962eebe6feb2850776ca541691a5ab931b13c50a5e #01495
static Node *bitor(Parser *p) {
  Node *node = bitxor(p);
  while (consume(p, '|')) node = mkintbin(p, ND_BITOR, node, bitxor(p));
  return node;
}

                                
//@fn 1 826a8e4b4a94835e2f37b36e9f19ebaca8096055d36dfdffd02e761de94e8cc1 #01496
static Node *bitxor(Parser *p) {
  Node *node = bitand(p);
  while (consume(p, '^')) node = mkintbin(p, ND_BITXOR, node, bitand(p));
  return node;
}

                                    
//@fn 1 76ee5409b7a38a38b634bd15e011dd5934f3ab0952f0a76469f3ec70892fcd7e #01497
static Node *bitand(Parser *p) {
  Node *node = equality(p);
  while (consume(p, '&')) node = mkintbin(p, ND_BITAND, node, equality(p));
  return node;
}

                                                             
//@fn 1 74d5d4d2e70216b2891902c43ac3bff4ff783c3dc63865d31116deba3238a298 #01498
static Node *equality(Parser *p) {
  Node *node = relational(p);
  for (;;) {
    if (consume_str(p, "==")) node = mkbin(ND_EQ, node, relational(p));
    else if (consume_str(p, "!=")) node = mkbin(ND_NE, node, relational(p));
    else return node;
  }
}

                                                                        
//@fn 1 9c9d088c15bf9f16a2c2171524b5f3bd822f161fc4ba595480d791543d5af5d3 #01499
static Node *relational(Parser *p) {
  Node *node = shift(p);
  for (;;) {
    if (consume(p, '<')) node = mkbin(ND_LT, node, shift(p));
    else if (consume_str(p, "<=")) node = mkbin(ND_LE, node, shift(p));
    else if (consume(p, '>')) node = mkbin(ND_GT, node, shift(p));
    else if (consume_str(p, ">=")) node = mkbin(ND_GE, node, shift(p));
    else return node;
  }
}

                                                             
//@fn 1 c0e95d0cad1ce46b0b2595fd12e714175aff39f9c7f272ab4065e4e817b5a8b4 #01500
static Node *shift(Parser *p) {
  Node *node = add(p);
  for (;;) {
    if (consume_str(p, "<<")) node = mkintbin(p, ND_SHL, node, add(p));
    else if (consume_str(p, ">>")) node = mkintbin(p, ND_SHR, node, add(p));
    else return node;
  }
}

                                 
                                                                       
                                                                          
                                                        
                                                     
                                                                     
                                                        
                                                     
                                                               
                                                                      
                                                     
  
                                                                       
                                                             
                                                                    
                                                                               
//@fn 1 1bc1a46b52b9750b8914f6648a71d00cd851a7b3eaa6325272c6d956a5941fe6 #01501
static int ptr_step_elem_width(int elem) {
                                                                   
                                            
  return ty_arr_stride(elem);
}

                                               
                                                               
                                       
                                                                  
                                                                  
                                                                   
                                                         
                                                    
  
                                                                      
                                                                     
                                              
                                                                    
                                                                          
                                                                        
                                                              
                                                                
//@fn 1 d45dece539eca5a038bc1bcc4bec58479e88dcaa211cb038405a6fd3d40b01d7 #01502
static void strict_ptr_step_check(NodeKind kind, Node *lhs, Node *rhs, Token *op_tok) {
  TernAddr l = {0}, r = {0};
  tern_addr_info(lhs, &l);
  tern_addr_info(rhs, &r);
  if (!l.is_addr && !r.is_addr) return;                                      
  if (kind == ND_SUB && l.is_addr && r.is_addr) return;                           
  TernAddr *a = (l.is_addr && !r.is_addr) ? &l
              : (r.is_addr && !l.is_addr) ? &r : NULL;
  if (!a) return;                                                               
  Node *other = (a == &l) ? rhs : lhs;
  if (is_dbl_node(other)) return;                                                
  int width = ptr_step_elem_width(a->elem);
  if (width <= 1) return;                                                      
  if (other->kind == ND_NUM) {
    long long n = other->val;
    if (n == 0) return;                                              
    long long bytes = (kind == ND_ADD) ? n : -n;
    error_at(op_tok->loc,
             "[E-STRICT-PTRSTEP] 裸指针 '%s' 按**字节**步进（FLINT 决策 40）：这个指针的元素宽度是 %d 字节，"
             "所以这里走的是 %lld 个**字节**，第 %d 个元素的偏移是 %lld 字节。"
             "要取元素请改用 p[i] / &p[i]（-strict 诊断）",
             kind == ND_ADD ? "+" : "-", width, bytes, other->val, n * width);
  }
  error_at(op_tok->loc,
           "[E-STRICT-PTRSTEP] 裸指针 '%s' 按**字节**步进（FLINT 决策 40）：这个指针的元素宽度是 %d 字节，"
           "所以 `p %s i` 拿到的是 i 个**字节**之后的地址，不是第 i 个元素。"
           "要取元素请改用 p[i] / &p[i]（-strict 诊断）",
           kind == ND_ADD ? "+" : "-", width, kind == ND_ADD ? "+" : "-");
}

                                 
                                                                       
                                                                          
                                                        
                                                           
                                                                       
//@fn 1 f6e2648f8c0a97632625110fa5b9402a0796620c44f462e13089334c8cc600d9 #01503
static Node *add(Parser *p) {
  Node *node = mul(p);
  for (;;) {
    Token *op_tok = p->tok;                                             
    if (consume(p, '+')) {
      Node *rhs = mul(p);
      if (flint_strict) strict_ptr_step_check(ND_ADD, node, rhs, op_tok);
      node = mkbin(ND_ADD, node, rhs);
    } else if (consume(p, '-')) {
      Node *rhs = mul(p);
      if (flint_strict) strict_ptr_step_check(ND_SUB, node, rhs, op_tok);
      node = mkbin(ND_SUB, node, rhs);
    } else return node;
  }
}

                                                   
//@fn 1 08994feb94ae8ebac5e1e0cf46e21129e282a07ef7d2341aaaffba6b056334e8 #01504
static Node *mul(Parser *p) {
  Node *node = unary(p);
  for (;;) {
    if (consume(p, '*')) node = mkbin(ND_MUL, node, unary(p));
    else if (consume(p, '/')) {
      Token *at = p->tok;
      Node *rhs = unary(p);
      check_div_zero(rhs, at->loc);
      node = mkbin(ND_DIV, node, rhs);
    }
    else if (consume(p, '%')) {
      Token *at = p->tok;
      Node *rhs = unary(p);
      check_div_zero(rhs, at->loc);
      node = mkintbin(p, ND_MOD, node, rhs);
    }
    else return node;
  }
}

                                                                         
                                                            
                                                      
                                                         
                                                  
//@fn 1 80a1be1e364a53a6cbcad0271adf5f98e12939e06ec51cac9b7f3b968ee7a3fd #01505
static int ptr_elem_ty(Node *n) {
  if (!n) return TY_INT;
  switch (n->kind) {
    case ND_VAR: case ND_CALL: case ND_APICALL:
                                      
      return (n->ty == TY_PTR || n->ty == TY_ARR) ? n->elem_ty : TY_INT;
    case ND_DEREF:
      return n->ty == TY_PTR ? n->elem_ty : TY_INT;
    case ND_ADD: case ND_SUB: {
                                                                       
      int a = n->lhs ? ptr_elem_ty(n->lhs) : TY_INT;
      if (a != TY_INT) return a;
      return n->rhs ? ptr_elem_ty(n->rhs) : TY_INT;
    }
    case ND_STR: return TY_CHAR;                        
                                                   
    case ND_CAST: return n->ty == TY_PTR ? n->elem_ty : TY_INT;
    default: return TY_INT;
  }
}

                                         
                                                                             
                                                        
                                                        
                                                                                 
                                                             
  
                                                                                       
                                                             
                                        
                              
                                                                                                 
                                                                                 
                                                                                                             
                                                                     
//@fn 1 0fc50783e011c9335909740e57bb826a3211fe2668d0c1b9f98330b21d93842a #01506
static bool tok_is_cast_type(Token *t) {
  if (!t || t->kind != TK_IDENT) return false;
  return type_kw_of(t) >= 0
      || is_ident(t, "void") || is_ident(t, "struct")
      || is_ident(t, "ptr");
}
                                                      
                                                                 
//@fn 1 f7cce4c8c955799b111bdd2727c47003b2b5b8fc24e90fe52d2f7ee969859c92 #01507
static bool is_cast_start(Parser *p) {
  return is_punct(p->tok, '(') && tok_is_cast_type(p->tok->next);
}
//@fn 1 67d97ca77e9e750ba0f492c3b47b2a5234f9a71013a23fd5f410416a33928e27 #01508
static char *cast_type_name(int ty) {
  return ty == TY_PTR ? "指针" : (char *)ty_name(ty);
}
//@fn 1 711f52905c816ef151392f83eca1f5508236ffea2760c3edff941e54d53509ec #01509
static Node *cast_expr(Parser *p) {
  Token *lp = p->tok;                       
  p->tok = p->tok->next;
  Token *tt = p->tok;                         
  int ty = type_kw_of(tt);                                                   
  int elem = TY_INT;                               
  bool is_ptr = false;
  if (ty >= 0) {             }
  else if (is_ident(tt, "void"))
    error_at(tt->loc, "不支持 (void) 转型：FLINT 没有 void 值（要丢弃结果就写成表达式语句）");
  else if (is_ident(tt, "struct"))
    error_at(tt->loc, "不支持 struct 转型：struct 没有整体值语义 —— 要换类型请声明一个 struct 指针变量"
                      "（v1.8.0 边界，见 SPEC）");
  else
    error_at(tt->loc, "不支持 (ptr) 转型：ptr 只是 api 返回类型的关键字，"
                      "指针类型请写 int* / char* / double* / int_64* / uint_32*");
  p->tok = p->tok->next;
  if (consume(p, '*')) {                      
    is_ptr = true;
    elem = ty;
    ty = TY_PTR;
  }
  if (is_punct(p->tok, '['))
    error_at(p->tok->loc, "不支持数组转型：数组没有整体值语义 —— 要字节视图请用 char*");
  if (!is_punct(p->tok, ')'))
    error_at(p->tok->loc, "转型写法是 (类型)表达式 —— 期望 ')'"
                          "（类型可写 int / int_32 / int_64 / char / double / uint_8 / uint_32 / uint_64，"
                          "或它们加 * 的指针类型）");
  p->tok = p->tok->next;
  Node *operand = unary(p);
  if (!operand) error_at(lp->loc, "内部错误：转型缺少操作数");
                                           
  if (operand->ty == TY_FUNCPTR || operand->kind == ND_FUNC_ADDR)
    error_at(lp->loc, "函数指针不能转型（代码地址带签名，转成数据指针会丢签名）——"
                      "要调用就写 int (*fp)(...)，要地址就写 &函数名");
  bool from_addr = parse_is_addr_value(operand);
  bool from_dbl = expr_is_dbl(operand);
  if (is_ptr) {
                                                           
                                                                   
                                                         
                                                                      
    if (!from_addr && !(operand->ty == TY_INT64 || operand->ty == TY_UINT64))
      error_at(lp->loc, "指针转型的源必须是地址值（指针 / 数组名 / &x / 字符串 / new）"
                        "或一个 int_64/uint_64（64 位值不丢位）——"
                        "32 位整数不能转指针（T1 边界：地址值与 32 位 int 不能互相装；空指针请写 int *p = 0;）");
    Node *c = new_node(ND_CAST, operand, NULL);
    c->ty = TY_PTR;
    c->elem_ty = elem;
    c->struct_idx = -1;
    c->loc = lp->loc;
    return c;
  }
                                                          
  if (from_addr)
    error_at(lp->loc, "地址值（64 位）不能转成 %s —— 转型不提供「地址 ↔ 整数」通道"
                      "（T1 边界：地址值不能装进 int，反向同理）。要地址请用指针变量承接，"
                      "要数值请从字段/字节取出",
             cast_type_name(ty));
                                                                                         
                          
  if (ty_is8(ty) && from_dbl)
    error_at(lp->loc, "不支持 (%s)double：v1 的 double 截断只有 (int) / (int_64) / (uint_32) / (uint_64)"
                      "（越界 = 0x80000000，同 C）。请写 (%s)(int)值，把两步写清", ty_name(ty), ty_name(ty));
  Node *c = new_node(ND_CAST, operand, NULL);
  c->ty = ty;
  c->loc = lp->loc;
  return c;
}

                                                    
                            
//@fn 1 01a4b883176b339c185012db50e3525ab2e31996c2c958b0e6aef92f11e1cc04 #01510
static Node *unary(Parser *p) {
                                                                            
  if (is_cast_start(p)) return cast_expr(p);
  if (consume(p, '+')) return unary(p);
  if (consume(p, '-')) {
                                                                           
                                                        
    Node *operand = unary(p);
                                                           
                                         
    int fv;
    if (fold_un_const(ND_NEG, operand, &fv)) return new_num(fv);
    Node *neg = new_node(ND_NEG, operand, NULL);
    if (is_dbl_node(operand)) neg->ty = TY_DOUBLE;
    else {
                                                                  
                                                    
      int rt = int_promote(expr_ty_of(operand));
      if (ty_isint(rt)) neg->ty = rt;
    }
    return neg;
  }
  if (consume(p, '!')) {
    Node *operand = unary(p);
    if (is_dbl_node(operand))
      error_at(p->tok->loc, "! 不支持 double（先比较：d != 0.0）");
    int fv;
    if (fold_un_const(ND_NOT, operand, &fv)) return new_num(fv);                         
    return new_node(ND_NOT, operand, NULL);
  }
  if (consume(p, '~')) {
    Node *operand = unary(p);
    if (is_dbl_node(operand))
      error_at(p->tok->loc, "~ 不支持 double（位运算只对整数）");
    int fv;
    if (fold_un_const(ND_BITNOT, operand, &fv)) return new_num(fv);                             
    Node *n = new_node(ND_BITNOT, operand, NULL);
    int rt = int_promote(expr_ty_of(operand));                            
    if (ty_isint(rt)) n->ty = rt;
    return n;
  }
  if (consume(p, '&')) {
                                                      
                                                  
    if (p->tok->kind == TK_IDENT && !is_keyword(p->tok)) {
      LVar *v0 = find_lvar(p, p->tok);                          
      if (!v0) {
        int fai = find_func(p->prog, p->tok);
        bool is_call = p->tok->next && is_punct(p->tok->next, '(');
        if (fai >= 0 && !is_call) {
          Node *n = new_node(ND_FUNC_ADDR, NULL, NULL);
          n->func_index = fai;
          p->tok = p->tok->next;
          return n;
        }
      }
    }
    Node *operand = unary(p);
                                                                     
                                                                           
                                                           
    if (operand->kind == ND_ADD && operand->ty == TY_STRUCT && operand->struct_idx >= 0)
      return operand;
    if (operand->kind != ND_VAR && operand->kind != ND_DEREF)
      error_at(p->tok->loc, "& 需要变量/数组名/字段/函数名（&x &a &p.x &a[i] &f）");
    return new_node(ND_ADDR, operand, NULL);
  }
  if (consume(p, '*')) {
                                                                    
                                                                      
                                                                  
                                                 
    Node *op = unary(p);
                                                             
                              
    if (op->ty == TY_FUNCPTR)
      error_at(p->tok->loc, "函数指针不能解引用：要调用就写 fp(实参)（间接调用），"
                            "要存地址就写 &函数名");
    Node *d = new_node(ND_DEREF, op, NULL);
                                                                 
                                                             
    int pe = ptr_elem_ty(op);
    if (ty_is8(pe))
      d->ty = pe;                                                                       
                                                                        
                                                                           
    else if (pe == TY_DOUBLE)
      d->ty = TY_DOUBLE;
                                                                      
                                                                  
                                                      
                                            
    else if (ty_is64(pe))
      d->ty = pe;
    else if (pe == TY_UINT32)
      d->ty = TY_UINT32;                                                      
                                                                  
                                                                    
                                                 
    else if (pe == TY_PTR)
      error_at(p->tok->loc, "指针数组请用下标访问（`char *a[N]` 的 a[i]）——"
                            "`*a` / `*(a+i)` 暂不支持（本版拿不到元素的指向类型，按 32 位读半个指针会静默错值）");
    return d;
  }
  if (consume_str(p, "++")) {
    Node *operand = unary(p);
    if (!is_lvalue(operand))
      error_at(p->tok->loc, "++ 需要可修改的变量或 *p（左值）");
                                                    
      check_field_incr(p, operand);
      check_dbl_incr(p, operand);
      Node *n = new_node(ND_PRE_INC, operand, NULL);
      if (expr_is_i64(operand)) n->ty = expr_ty_of(operand);                                               
      else if (expr_is_u32(operand)) n->ty = TY_UINT32;                                         
      return n;
  }
  if (consume_str(p, "--")) {
    Node *operand = unary(p);
    if (!is_lvalue(operand))
      error_at(p->tok->loc, "-- 需要可修改的变量或 *p（左值）");
    check_field_incr(p, operand);
    check_dbl_incr(p, operand);
    Node *n = new_node(ND_PRE_DEC, operand, NULL);
    if (expr_is_i64(operand)) n->ty = expr_ty_of(operand);                                  
    else if (expr_is_u32(operand)) n->ty = TY_UINT32;
    return n;
  }
  return pow_expr(p);
}

                                                     
                                                                      
                                                  
                                 
//@fn 1 8d93b8af52638aba0ea3838312ef0dd13a3b6a3c0ee7524f9bb1c2f0af199107 #01511
static Node *pow_expr(Parser *p) {
  Node *node = postfix(p);
  if (consume_str(p, "^^")) {
                                                                   
                                                                
    Node *rexp = unary(p);
    if (is_dbl_node(node) || is_dbl_node(rexp)) {
      error_at(p->tok->loc, "^^ 暂不支持 double（阶段1：幂只有整数版）——请写 d = d * d * d 或等阶段2 的浮点幂");
    }
                                                                    
    if (expr_is_i64(node) || expr_is_i64(rexp)) {
      error_at(p->tok->loc, "^^ 暂不支持 64 位整数（int_64/uint_64；快速幂是 32 位累加器，会静默截断高 32 位）——"
                            "请改成连乘/循环，或先显式收窄");
    }
    node = new_node(ND_POW, node, rexp);
  }
  return node;
}

                                                                    
                                                      
                                                          
                                                                               
                                               
                                                               
                                                    
                                                                  
                          
                                                                         
                                                                       
                                                                   
                          
                                                     
                                                       
                                     
                                   
                                              

                                    
//@fn 1 078b9a8e78e5c89fb0b451081ed9befca12fc7b09c5d9187b665c50203ac07bd #01512
static bool name_eq_ci(const char *a, const char *b) {
  for (; *a && *b; a++, b++) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
    if (ca != cb) return false;
  }
  return *a == '\0' && *b == '\0';
}

                                                        
//@fn 1 44b05d4b8e2f0ce85f5fd450ca3e6f16b9cd03fd16784ddb6ed01a4d09d3c15a #01513
static int find_method_func(Program *prog, const char *sname, const char *mname) {
  int sn = (int)strlen(sname), mn = (int)strlen(mname);
  if (sn + mn + 2 > 200) return -1;
  char exact[200];
  memcpy(exact, sname, (size_t)sn);
  exact[sn] = '_';
  memcpy(exact + sn + 1, mname, (size_t)mn);
  exact[sn + 1 + mn] = '\0';
  int hit = find_func_by_name(prog, exact);
  if (hit >= 0) return hit;
  int found = -1, cnt = 0;
  for (int i = 0; i < prog->nfuncs; i++) {
    const char *fn = prog->funcs[i].name;
    if ((int)strlen(fn) != sn + 1 + mn) continue;
    if (fn[sn] != '_') continue;
    if (strncmp(fn + sn + 1, mname, (size_t)mn) != 0) continue;
    char seg[200];
    memcpy(seg, fn, (size_t)sn);
    seg[sn] = '\0';
    if (!name_eq_ci(seg, sname)) continue;
    found = i;
    cnt++;
  }
  if (cnt > 1) return -2;
  return found;
}

                                                          
                                                     
//@fn 1 afa1c3beb38260eeeff6cf15909d76d07a12a004b39ed8d66d2528dc15dbf29f #01514
static int struct_field_lookup(StructDef *s, Token *fn, int *fty, int *felem, int *fsid) {
  *fty = TY_INT;
  *felem = TY_INT;
  if (fsid) *fsid = -1;
  if (fn->kind != TK_IDENT) return -1;
  for (int i = 0; i < s->nfields; i++)
    if ((int)strlen(s->fields[i].name) == fn->len
        && strncmp(s->fields[i].name, fn->loc, (size_t)fn->len) == 0) {
      *fty = s->fields[i].ty;
      *felem = s->fields[i].elem;
      if (fsid) *fsid = s->fields[i].sid;
      return s->fields[i].offset;
    }
  return -1;
}

                                                  
                                                   
//@fn 1 53048785ad0cd7310f493856dfecfc0d495420cce8c320f996a3444466a9954e #01515
static Node *call_arg_norm(Parser *p, FuncDef *fn, int nargs, Node *arg) {
  if (arg->kind == ND_VAR && (arg->is_own || arg->is_share))
    error_at(p->tok->loc, "own/share 指针不能作实参（所有权语义，拷贝初始化专属 v0.9）");
  bool by_addr = fn->param_ref[nargs] || fn->param_ty[nargs] == TY_PTR
              || fn->param_ty[nargs] == TY_FUNCPTR;                                 
                                                        
                                                                      
                                  
  int pty = (nargs < fn->nargs) ? fn->param_ty[nargs] : TY_INT;
  if (!by_addr && ty_is64(pty)) {
    if (expr_is_dbl(arg))
      error_at(p->tok->loc, "这个形参是 %s——double 实参不支持（两者互转只走显式转型），请先 (int)值 再 (…)",
               ty_name(pty));
                                          
    arg = parse_is_addr_value(arg) ? arg : expr_widen_to64(arg, ty_uns(pty));
  } else if (!by_addr && expr_is_i64(arg)) {
    error_at(p->tok->loc, "这个形参是 %s——%s 实参会被静默截断高 32 位（超出范围的部分丢掉），"
                          "请显式转型（或把形参声明成 %s）",
              ty_name(pty), ty_name(expr_ty_of(arg)), ty_name(expr_ty_of(arg)));
  } else if (!by_addr && ty_uns(pty) && expr_is_dbl(arg)) {
    error_at(p->tok->loc, "这个形参是 %s——double 实参不支持（两者互转只走显式转型）", ty_name(pty));
  }
  if (!by_addr && nargs < fn->nargs && fn->param_ty[nargs] == TY_DOUBLE) {
    arg = widen_dbl(arg);
  } else if (!by_addr && expr_is_dbl(arg)) {
    error_at(p->tok->loc, "这个形参是 int——double 实参请写 to_int(值) 显式转换（不静默截断小数），"
                          "或把形参也改成 double");
  }
                                            
  if (fn->param_ty[nargs] == TY_FUNCPTR) {
    int want = fn->param_sig[nargs];
                                               
    if (arg->ty == TY_FUNCPTR && arg->fn_sig != FN_SIG_NONE) {
      if (want != FN_SIG_NONE
          && !sig_equal(p->prog, &p->prog->sigs[want], &p->prog->sigs[arg->fn_sig]))
        error_at(p->tok->loc, "实参函数指针的签名与形参不一致（形参需要 %s）——"
                              "右边这个函数指针是另一套签名", sig_desc(p->prog, want));
    } else if (arg->kind == ND_FUNC_ADDR) {
      if (want != FN_SIG_NONE
          && !sig_equal_func(p->prog, &p->prog->sigs[want], &p->prog->funcs[arg->func_index]))
        error_at(p->tok->loc, "实参 '&%s' 的签名与形参不一致（需要 %s）",
                 p->prog->funcs[arg->func_index].name, sig_desc(p->prog, want));
    } else {
      error_at(p->tok->loc, "函数 '%s' 的第 %d 个形参收的是函数指针——请传「&函数名」或函数指针变量",
               fn->name, nargs + 1);
    }
  }
  if (fn->param_ref[nargs]) {
                                             
    if (arg->kind != ND_VAR)
      error_at(p->tok->loc, "引用形参需要变量实参（如 swap(a, b)）");
    arg = new_node(ND_ADDR, arg, NULL);
  }
  return arg;
}

                                                               
                                                            
//@fn 1 80b2fbaea32bf0905c3bcea614c6fff1317336a1a1e4c889d00c90d1fdd6be03 #01516
static Node *call_finish(Parser *p, FuncDef *fn, int fi, Node *head, int nargs, char *fn_loc) {
  Node **cur = &head;
  while (*cur) cur = &(*cur)->next;
  if (!is_punct(p->tok, ')')) {
    for (;;) {
      if (nargs >= FUNC_MAX_ARGS)
        error_at(p->tok->loc, "实参最多 %d 个（前 4 个走 rcx/rdx/r8/r9、第 5 个起走栈参；v1.4.26 由 4 抬到 %d）",
                 FUNC_MAX_ARGS, FUNC_MAX_ARGS);
                                                   
                                            
      if (nargs >= fn->nargs)
        error_at(p->tok->loc, "实参个数超过函数 '%s' 的形参个数（%d 个）", fn->name, fn->nargs);
      Node *arg = assign(p);                
      arg = call_arg_norm(p, fn, nargs, arg);
      *cur = arg;
      cur = &arg->next;
      nargs++;
      if (!consume(p, ',')) break;
    }
  }
  skip(p, ')');
  if (nargs != fn->nargs)
    error_at(p->tok->loc, "函数 '%s' 需要 %d 个实参，这里只给了 %d 个（FLINT 没有默认实参）",
             fn->name, fn->nargs, nargs);
  Node *call = new_node(ND_CALL, NULL, head);
  call->func_index = fi;
  call->nargs = nargs;
  call->is_void = fn->ret_void;                         
                                                      
                                                    
  call->ty = fn->ret_void ? TY_INT : fn->ret_ty;
  call->elem_ty = fn->ret_elem;
  call->struct_idx = fn->ret_struct;
  call->loc = fn_loc;                      
  return call;
}

                                                     
                                                    
                                                                  
                             
//@fn 1 e6eb6fd3601ae5cef7613606bd58170ac4063b8e71c8cb7e064d43936342b486 #01517
static void method_vs_field_guard(Parser *p, int sidx, Token *name) {
  StructDef *s = &p->prog->structs[sidx];
  int fty = TY_INT, felem = TY_INT;
  if (struct_field_lookup(s, name, &fty, &felem, NULL) >= 0)
    error_at(name->loc, "'%.*s' 是结构体 %s 的**字段**，不是方法——FLINT 用括号区分："
                        "不带括号 recv.%.*s 读字段，带括号 recv.%.*s(...) 才是方法糖"
                        "（糖摊平后要找的自由函数是 '%s_%.*s'）；字段不可调用",
             name->len, name->loc, s->name, name->len, name->loc,
             name->len, name->loc, s->name, name->len, name->loc);
}

                                            
                                          
//@fn 1 6b4ab9d1aaf1c37e19a095566ddd9f4ce7f12a07763dca3a68d85a4c00fcfc52 #01518
static void no_such_field_error(Parser *p, StructDef *s, Token *fn) {
  if (fn->kind == TK_IDENT && fn->len < 200) {
    char mname[200];
    memcpy(mname, fn->loc, (size_t)fn->len);
    mname[fn->len] = '\0';
    int fi = find_method_func(p->prog, s->name, mname);
    if (fi >= 0)
      error_at(fn->loc, "'%.*s' 不是结构体 %s 的字段，但存在自由函数 '%s'——"
                        "方法调用点糖**必须带括号**：写 recv.%.*s(实参)（糖摊平后要找的是 '%s_%.*s'；"
                        "不带括号当值用不支持）",
               fn->len, fn->loc, s->name, p->prog->funcs[fi].name,
               fn->len, fn->loc, s->name, fn->len, fn->loc);
  }
  error_at(fn->loc, "结构体 %s 无字段 '%.*s'", s->name, fn->len, fn->loc);
}

                                   
                                                             
                                                    
                                                              
//@fn 1 9b37c23663b0e81af4dd64a4a3235d744e995e714d0e1bbf5ecb5a22eef7ef66 #01519
static Node *method_call(Parser *p, Node *recv, bool value_recv, int sidx, const char *recv_desc) {
  StructDef *s = &p->prog->structs[sidx];
  Token *mtok = p->tok;
  char mname[200];
  if (mtok->len >= (int)sizeof(mname))
    error_at(mtok->loc, "方法名过长（%d 字节）", mtok->len);
  memcpy(mname, mtok->loc, (size_t)mtok->len);
  mname[mtok->len] = '\0';
  char sugar[300];
  snprintf(sugar, sizeof(sugar), "%s_%.*s", s->name, mtok->len, mtok->loc);
  int fi = find_method_func(p->prog, s->name, mname);
  if (fi == -2)
    error_at(mtok->loc, "方法糖 'recv.%.*s(...)'（%s）摊平后要找的自由函数名有歧义："
                        "'%s' 与「忽略大小写的类型名段」都能匹配到多个函数——"
                        "请把类型名段的大小写写准（命名约定 = 结构体名_方法名，精确名 '%s'）",
             mtok->len, mtok->loc, recv_desc, mname, sugar);
  if (fi < 0)
    error_at(mtok->loc, "方法糖 'recv.%.*s(...)'（%s）摊平后要找的自由函数 '%s' 不存在——"
                        "方法就是普通自由函数：定义 int %s(struct %s *self, ...)，首参由调用方自动补 &recv"
                        "（命名约定 = 类型名_函数名）",
             mtok->len, mtok->loc, recv_desc, sugar, sugar, s->name);
  FuncDef *fn = &p->prog->funcs[fi];
  if (fn->nargs < 1)
    error_at(mtok->loc, "方法糖 'recv.%.*s(...)' 找到的 '%s' 一个形参都没有——"
                        "方法的首参必须是接收者（struct %s *self）", mtok->len, mtok->loc, fn->name, s->name);
                                                           
  Node *arg0;
  if (fn->param_ref[0]) {
    if (!value_recv)
      error_at(mtok->loc, "方法糖 'recv.%.*s(...)' 找到的 '%s' 首参是引用形参（struct %s &self）——"
                          "引用形参只适用于结构体**值**接收者（m.f(...)）；指针接收者请把首参写成 struct %s *self",
               mtok->len, mtok->loc, fn->name, s->name, s->name);
    arg0 = recv;                                                 
  } else if (fn->param_ty[0] == TY_PTR) {
    arg0 = value_recv ? new_node(ND_ADDR, recv, NULL) : recv;
  } else {
    error_at(mtok->loc, "方法糖 'recv.%.*s(...)' 找到的 '%s' 首参不是接收者指针/引用（收的是值形参）——"
                        "糖摊平后要传的是接收者地址，首参请写 struct %s *self",
             mtok->len, mtok->loc, fn->name, s->name);
    arg0 = NULL;
  }
  char *fn_loc = mtok->loc;                                   
  p->tok = p->tok->next;                           
  skip(p, '(');
  arg0 = call_arg_norm(p, fn, 0, arg0);
  return call_finish(p, fn, fi, arg0, 1, fn_loc);
}

                                                                    
                                                        
                                                 
//@fn 1 7bfffb6ce1cd84a5909d38b4a29687718f821bc56ada766ccec84cec7bbd6a42 #01520
static bool fp_const_index(Node *n, int *out) {
  long long a;
  int tmp;
  if (!n) return false;
  switch (n->kind) {
    case ND_NUM: a = n->val; break;
    case ND_NEG:
      if (!fp_const_index(n->lhs, &tmp)) return false;
      a = -(long long)tmp;
      break;
    case ND_ADD:
      if (!fp_const_index(n->lhs, &tmp)) return false;
      a = tmp;
      if (!fp_const_index(n->rhs, &tmp)) return false;
      a += tmp;
      break;
    case ND_SUB:
      if (!fp_const_index(n->lhs, &tmp)) return false;
      a = tmp;
      if (!fp_const_index(n->rhs, &tmp)) return false;
      a -= tmp;
      break;
    default: return false;
  }
  if (a < -2147483647LL - 1 || a > 2147483647LL) return false;                            
  *out = (int)a;
  return true;
}

//@fn 1 3257cf7c8103ed2ca3892ffcfbac2dc669a2d54adcf5b576574e808532d63ba5 #01521
static Node *postfix(Parser *p) {
  Node *node = primary(p);
  for (;;) {
    if (consume(p, '[')) {
                                              
                                                                
                                                                      
                                                       
      if (node->ty == TY_ARR && node->elem_ty == TY_FUNCPTR) {
                                             
                                                
        int alen = 0;
        int asig = FN_SIG_NONE;
        char *aname = "?";
        if (node->kind != ND_VAR)
          error_at(p->tok->loc, "函数指针数组的下标只支持数组变量形态 ops[i]"
                                "（表达式结果下标暂不支持）");
        if (node->is_global) {
          GlobalVar *gg = &p->prog->globals[node->offset];
          alen = gg->arr_len;
          asig = gg->fn_sig;
          aname = gg->name;
        } else {
          LVar *av = lv_by_offset(p->all_lvars, node->offset);
          if (!av || av->ty != TY_ARR || av->elem_ty != TY_FUNCPTR)
            error_at(p->tok->loc, "内部错误：找不到函数指针数组 '%s' 的声明信息", av ? av->name : "?");
          alen = av->arr_len;
          asig = av->fn_sig;
          aname = av->name;
        }
        Token *idx_tok = p->tok;
        Node *idx = expr(p);
        skip(p, ']');
                                                        
                                                           
        int cidx = 0;
        if (fp_const_index(idx, &cidx) && (cidx < 0 || cidx >= alen))
          error_at(idx_tok->loc, "函数指针数组 '%s' 的常量下标 %d 越界（合法下标 0..%d）",
                   aname, cidx, alen - 1);
        Node *scaled = new_node(ND_MUL, idx, new_num(ty_arr_stride(TY_FUNCPTR)));
        Node *addr = new_node(ND_ADD, node, scaled);
        Node *d = new_node(ND_DEREF, addr, NULL);
        d->ty = TY_FUNCPTR;
        d->fn_sig = asig;
        d->loc = idx_tok->loc;
        node = d;
        continue;
      }
                                                               
                                                                       
                                                                                             
                                                                                            
                                                                                   
                                           
                                                                         
                                                                       
      if (node->ty == TY_ARR && node->elem_ty == TY_STRUCT) {
        if (node->struct_idx < 0)
          error_at(p->tok->loc, "内部错误：struct 数组缺少结构体下标（parse 应已带上）");
        int alen = -1;                                                 
        if (node->kind == ND_VAR) {
          if (node->is_global) alen = p->prog->globals[node->offset].arr_len;
          else { LVar *av = lv_by_offset(p->all_lvars, node->offset); if (av) alen = av->arr_len; }
        }
        int stride = 8 * ((p->prog->structs[node->struct_idx].size + 7) / 8);
        Token *idx_tok = p->tok;
        Node *idx = expr(p);
        skip(p, ']');
                                                                
        if (is_punct(p->tok, '['))
          error_at(p->tok->loc, "struct 数组只支持一维下标（二维 `es[i][j]` 暂不支持）——"
                                "要二维请写一维 `es[i*cols + j]` 自己算");
        if (flint_strict && idx->kind == ND_NUM && alen > 0
            && (idx->val < 0 || idx->val >= alen))
          error_at(idx_tok->loc, "[E-STRICT-BOUNDS] 常量下标 %d 越界：这个 struct 数组只有 %d 个元素"
                                 "（合法下标 0..%d）", idx->val, alen, alen - 1);
        Node *scaled = new_node(ND_MUL, idx, new_num(stride));
        Node *addr = new_node(ND_ADD, node, scaled);
        addr->ty = TY_STRUCT;                                       
        addr->struct_idx = node->struct_idx;
        node = addr;
        continue;
      }
                                              
                                                                
                                                                 
                                                                        
                                                   
                                                                   
      if (node->ty == TY_STRUCT) {
        if (node->kind != ND_VAR || node->struct_idx < 0 || node->is_global)
          error_at(p->tok->loc, "这里不能下标（struct 数组下标只支持局部变量形态 a[i]，"
                                "二维 a[i][j] 与表达式结果下标都不支持）");
        LVar *av = lv_by_offset(p->all_lvars, node->offset);
        int alen = av ? av->arr_len : 0;
        if (alen <= 0)
          error_at(p->tok->loc, "结构体变量 '%s' 不是数组，不能下标"
                                "（要写 a[i] 得先声明成 struct 类型名 %s[N];）",
                   av ? av->name : "?", av ? av->name : "?");
        int stride = 8 * ((p->prog->structs[node->struct_idx].size + 7) / 8);               
        Token *idx_tok = p->tok;                                        
        Node *idx = expr(p);
        skip(p, ']');
                                                        
        if (flint_strict && idx->kind == ND_NUM && (idx->val < 0 || idx->val >= alen))
          error_at(idx_tok->loc, "[E-STRICT-BOUNDS] 常量下标 %d 越界：这个 struct 数组只有 %d 个元素"
                                 "（合法下标 0..%d）", idx->val, alen, alen - 1);
        Node *scaled = new_node(ND_MUL, idx, new_num(stride));
        Node *addr = new_node(ND_ADD, node, scaled);
        addr->ty = TY_STRUCT;                                       
        addr->struct_idx = node->struct_idx;
        node = addr;
        continue;
      }
                                                                       
                                                                 
                                                                       
                                                                    
                                                                                
                                                                                 
      if (node->ty == TY_PTR && node->struct_idx >= 0) {
        int stride = 8 * ((p->prog->structs[node->struct_idx].size + 7) / 8);
        Node *idx = expr(p);
        skip(p, ']');
        Node *scaled = new_node(ND_MUL, idx, new_num(stride));
        Node *addr = new_node(ND_ADD, node, scaled);
        addr->ty = TY_STRUCT;                                       
        addr->struct_idx = node->struct_idx;
        node = addr;
        continue;
      }
                                                    
                                                                       
                                                               
                                                             
                                                                           
      if (node->kind != ND_VAR && node->kind != ND_CALL && node->kind != ND_DEREF
          && node->kind != ND_ADD && node->kind != ND_SUB)
        error_at(p->tok->loc, "下标需要数组名或指针变量");
      if (node->ty != TY_ARR && node->ty != TY_PTR)
        error_at(p->tok->loc, "下标对象须为数组或指针");
      Token *idx_tok = p->tok;                                           
      Node *idx = expr(p);
      skip(p, ']');
                                               
                                                           
                                                   
                                                            
      if (flint_strict && idx->kind == ND_NUM && node->kind == ND_VAR && node->ty == TY_ARR) {
        int len = -1;
        if (node->is_global) len = p->prog->globals[node->offset].arr_len;
        else { LVar *av = lv_by_offset(p->all_lvars, node->offset); if (av) len = av->arr_len; }
        if (len > 0 && (idx->val < 0 || idx->val >= len))
          error_at(idx_tok->loc, "[E-STRICT-BOUNDS] 常量下标 %d 越界：这个数组只有 %d 个元素"
                                 "（合法下标 0..%d）", idx->val, len, len - 1);
      }
                                                                
                                                                       
                                                               
                                                 
      int cols2 = 0;
      const char *arr_name = "?";
      if (node->kind == ND_VAR && node->ty == TY_ARR && !node->is_global) {
        LVar *av = lv_by_offset(p->all_lvars, node->offset);
        if (av) { cols2 = av->cols; arr_name = av->name; }
      }
      if (cols2 > 0) {
        if (!is_punct(p->tok, '['))
          error_at(idx_tok->loc, "二维数组 '%s' 需要两个下标（m[行][列]）——"
                                 "只写一维会静默读到别的行", arr_name);
        p->tok = p->tok->next;
        Token *idx2_tok = p->tok;
        Node *idx2 = expr(p);
        skip(p, ']');
        if (flint_strict && idx2->kind == ND_NUM && (idx2->val < 0 || idx2->val >= cols2))
          error_at(idx2_tok->loc, "[E-STRICT-BOUNDS] 常量列下标 %d 越界：这个二维数组只有 %d 列"
                                  "（合法列下标 0..%d）", idx2->val, cols2, cols2 - 1);
        idx = new_node(ND_ADD, new_node(ND_MUL, idx, new_num(cols2)), idx2);
      }
                                                               
                                                                
      int elem = node->elem_ty;
                                                                
                                                           
                                                                          
                                                         
                                                                
                                                    
      int ptr_arr_elem = TY_INT;
      if (elem == TY_PTR) {
        LVar *av = (node->kind == ND_VAR && !node->is_global)
                 ? lv_by_offset(p->all_lvars, node->offset) : NULL;
        if (!av || av->ty != TY_ARR || av->elem_ty != TY_PTR)
          error_at(p->tok->loc, "指针数组的下标只支持局部数组变量形态 names[i]"
                                "（v2.12 边界：全局/结构体字段/表达式结果下标暂不支持）");
        ptr_arr_elem = av->elem_ptr_ty;
      }
                                                  
                                                                                 
                                                                          
                                                                                 
                                                   
      int esize_bytes = ty_arr_stride(elem);                                                       
      Node *scaled = new_node(ND_MUL, idx, new_num(esize_bytes));
      Node *addr = new_node(ND_ADD, node, scaled);
      node = new_node(ND_DEREF, addr, NULL);
                                                              
                                                                                      
                                                                                  
      if (elem == TY_PTR) {
        node->ty = TY_PTR;
        node->elem_ty = ptr_arr_elem;
        node->struct_idx = -1;
      } else {
        node->ty = ty_isint(elem) || elem == TY_DOUBLE ? elem : TY_INT;
      }
    } else if (consume(p, '.')) {
                                            
                                                                              
                                               
      Token *mname0 = p->tok;
      bool mcall = (mname0->kind == TK_IDENT && mname0->next && is_punct(mname0->next, '('));
      bool recv_val = (node->kind == ND_VAR && node->ty == TY_STRUCT && node->struct_idx >= 0);
                                                                       
                                                                
      bool recv_el = (node->kind == ND_ADD && node->ty == TY_STRUCT && node->struct_idx >= 0);
                                                       
                                                                  
      bool recv_ptr = (node->kind == ND_VAR && node->ty == TY_PTR && node->struct_idx >= 0);
      if (recv_ptr && !mcall)
        error_at(mname0->loc, "'.' 左侧是指向结构体的指针：**字段**访问请写 '->'（p->x）；"
                              "只有方法调用点 p.%.*s(...) 才允许用 '.'", mname0->len, mname0->loc);
                                                          
                                                       
      if (mcall && recv_el)
        error_at(mname0->loc, "struct 数组元素上的方法调用点糖暂不支持（a[i].%.*s(...)）——"
                              "请手写自由函数形式：类型名_%.*s(&a[i], ...)",
                 mname0->len, mname0->loc, mname0->len, mname0->loc);
      if (mcall && (recv_val || recv_ptr)) {
                                                      
        method_vs_field_guard(p, node->struct_idx, mname0);
        node = method_call(p, node, recv_val, node->struct_idx,
                           recv_val ? "值接收者" : "指针接收者的点号形式");
        continue;
      }
                                                                         
      if (mcall && node->kind == ND_DEREF && node->lhs
          && node->lhs->ty == TY_PTR && node->lhs->struct_idx >= 0) {
        method_vs_field_guard(p, node->lhs->struct_idx, mname0);
        node = method_call(p, node->lhs, false, node->lhs->struct_idx, "解引用链 (*p) 接收者");
        continue;
      }
      if (!recv_val && !recv_el) {
                                                                   
        if (mcall) {
          bool addr_like = (node->ty == TY_STRUCT) || (node->ty == TY_PTR && node->struct_idx >= 0);
          if (addr_like)
            error_at(mname0->loc, "接收者是**表达式结果**而不是变量：'.' 形式的方法调用点糖要取接收者的地址"
                                  "（糖摊平后首参 = &recv），对 f()/(a+b) 这类临时量取地址是错的——"
                                  "指针接收者请写 recv->%.*s(...)（f()->g(...) 合法；f().g(...) 是编译期错误）",
                     mname0->len, mname0->loc);
          error_at(mname0->loc, "接收者的类型不是结构体（这是方法调用点糖 'recv.%.*s(...)' 的形态，"
                                "糖摊平后 = 类型名_%.*s(&recv, ...)）——接收者须是 struct 变量 / "
                                "指向 struct 的变量 / 解引用链 (*p)",
                   mname0->len, mname0->loc, mname0->len, mname0->loc);
        }
        error_at(p->tok->loc, "'.' 左侧须为结构体变量");
      }
      StructDef *s = &p->prog->structs[node->struct_idx];
      Token *fn = p->tok;
      int foff = -1;
      int fty = TY_INT;                         
      int felem = TY_INT;                                                         
      int fsid = -1;                                        
      foff = struct_field_lookup(s, fn, &fty, &felem, &fsid);
      if (foff < 0)
        no_such_field_error(p, s, fn);
      p->tok = p->tok->next;
                                                                     
                                                                                      
      if (fty == TY_ARR) {
        Node *da = new_node(ND_ADD, node, new_num(foff));
        da->ty = TY_ARR;
        da->elem_ty = felem;
                                                                    
                                                                   
                                                  
        da->struct_idx = (felem == TY_STRUCT) ? fsid : -1;
        node = da;
      } else if (fty == TY_STRUCT && fsid >= 0) {
                                                                        
                                                        
                                                                                   
                                                                               
        Node *da = new_node(ND_ADD, node, new_num(foff));
        da->ty = TY_STRUCT;
        da->struct_idx = fsid;                           
        da->elem_ty = TY_INT;                              
        node = da;
      } else {
        Node *d = new_node(ND_DEREF, new_node(ND_ADD, node, new_num(foff)), NULL);
        d->ty = fty;                                          
                                                                            
                                                                          
        if (fty == TY_PTR) {
          d->elem_ty = felem;
          d->struct_idx = fsid;                                             
        } else {
          d->struct_idx = -1;
        }
        node = d;
      }
    } else if (consume_str(p, "->")) {
                              
                                                      
                                                               
      Token *mname1 = p->tok;
      bool mcall1 = (mname1->kind == TK_IDENT && mname1->next && is_punct(mname1->next, '('));
      if (mcall1 && node->ty == TY_PTR && node->struct_idx >= 0) {
        method_vs_field_guard(p, node->struct_idx, mname1);                   
        node = method_call(p, node, false, node->struct_idx, "指针接收者的箭头形式");
        continue;
      }
                                                                                   
                                                                                        
      if (node->ty != TY_PTR || node->struct_idx < 0)
        error_at(p->tok->loc, "'->' 左侧须为指向结构体的指针");
      StructDef *s = &p->prog->structs[node->struct_idx];
      Token *fn = p->tok;
      int foff = -1;
      int fty = TY_INT;                         
      int felem = TY_INT;                                                         
      int fsid = -1;                                        
      foff = struct_field_lookup(s, fn, &fty, &felem, &fsid);
      if (foff < 0)
        no_such_field_error(p, s, fn);
      p->tok = p->tok->next;
                                                                     
                                                                                      
      if (fty == TY_ARR) {
        Node *da = new_node(ND_ADD, node, new_num(foff));
        da->ty = TY_ARR;
        da->elem_ty = felem;
                                                                    
                                                                   
                                                  
        da->struct_idx = (felem == TY_STRUCT) ? fsid : -1;
        node = da;
      } else if (fty == TY_STRUCT && fsid >= 0) {
                                                                   
        Node *da = new_node(ND_ADD, node, new_num(foff));
        da->ty = TY_STRUCT;
        da->struct_idx = fsid;
        da->elem_ty = TY_INT;
        node = da;
      } else {
        Node *d = new_node(ND_DEREF, new_node(ND_ADD, node, new_num(foff)), NULL);
        d->ty = fty;                                          
                                                                            
                                                                          
        if (fty == TY_PTR) {
          d->elem_ty = felem;
          d->struct_idx = fsid;                                             
        } else {
          d->struct_idx = -1;
        }
        node = d;
      }
    } else if (consume_str(p, "++")) {
      if (!is_lvalue(node))
        error_at(p->tok->loc, "++ 需要可修改的变量或 *p（左值）");
      check_field_incr(p, node);
      check_dbl_incr(p, node);
                                                               
                                                                
      bool i64 = expr_is_i64(node);
      int oty = expr_ty_of(node);                                        
      node = new_node(ND_POST_INC, node, NULL);
      if (i64) node->ty = oty;
      else if (oty == TY_UINT32) node->ty = TY_UINT32;
    } else if (consume_str(p, "--")) {
      if (!is_lvalue(node))
        error_at(p->tok->loc, "-- 需要可修改的变量或 *p（左值）");
      check_field_incr(p, node);
      check_dbl_incr(p, node);
                                            
      bool i64 = expr_is_i64(node);
      int oty = expr_ty_of(node);                          
      node = new_node(ND_POST_DEC, node, NULL);
      if (i64) node->ty = oty;
      else if (oty == TY_UINT32) node->ty = TY_UINT32;
    } else if (is_punct(p->tok, '(') && node->ty == TY_FUNCPTR) {
                                                            
                                                             
                                                                 
      if (node->fn_sig == FN_SIG_NONE)
        error_at(p->tok->loc, "内部错误：函数指针表达式缺少签名（取元素时应已从声明带上来）");
      node = parse_indirect_call_core(p, node, node->fn_sig, p->tok);
      continue;
    } else {
      return node;
    }
  }
}

                                                   
                                   
                                                                                 
                                                      
                                                 
                                                                     
  
                        
                                                          
                                                                                
                                                                               
                                                             
                                                             
                                                                  
                                                                        
                                                     
//@fn 1 6ab78927e21cc085cfb801ac8810df78d809e4a492d1a955ac18dcad7cd0008a #01522
static long long sizeof_struct_size(Program *prog, int sidx) {
  if (sidx < 0 || sidx >= prog->nstructs)
    error("内部错误：sizeof 拿到的结构体下标越界（%d）", sidx);
  return prog->structs[sidx].size;
}

                             
                                                                          
                                                               
                                                                           
//@fn 1 38d1e7e6cb910c7f64a3b85a62dd92277d72c5ce8e2111ed27c3e500021c6ba2 #01523
static long long sizeof_elem_bytes(Program *prog, int ty, int elem_ty, int struct_idx) {
  if (ty == TY_STRUCT || elem_ty == TY_STRUCT) return sizeof_struct_size(prog, struct_idx);
  if (ty == TY_PTR || ty == TY_FUNCPTR) return 8;
  if (ty == TY_ARR) return ty_value_bytes(elem_ty);                                
  return ty_value_bytes(ty);
}

//@fn 1 8f4e1f3c1aa260488fe0f220bc6d55b1a64a418f728efaffd10160857c8fb7de #01524
static long long sizeof_obj_bytes(Program *prog, int ty, int elem_ty,
                                  int arr_len, int cols, int struct_idx) {
  bool is_arr = (ty == TY_ARR) || (ty == TY_STRUCT && arr_len > 0);
  if (is_arr) {
    long long n = (long long)(arr_len > 0 ? arr_len : 1) * (cols > 0 ? cols : 1);
    return n * sizeof_elem_bytes(prog, ty, elem_ty, struct_idx);
  }
  return sizeof_elem_bytes(prog, ty, elem_ty, struct_idx);
}

                                           
//@fn 1 03d360b158ab77567d3376a43157b6ea0a4a2d1f392ab8922c09e337de48825c #01525
static long long sizeof_var_bytes(Parser *p, Token *tok) {
  LVar *v = find_lvar(p, tok);
  if (v)
    return sizeof_obj_bytes(p->prog, v->ty, v->elem_ty, v->arr_len, v->cols, v->struct_idx);
  int gi = find_global(p->prog, tok);
  if (gi >= 0) {
    GlobalVar *g = &p->prog->globals[gi];
    return sizeof_obj_bytes(p->prog, g->ty, g->elem_ty, g->arr_len, 0, g->struct_idx);
  }
  int fi = find_func(p->prog, tok);
  if (fi >= 0)
    error_at(tok->loc, "sizeof(...) 的实参是函数名 '%.*s' —— 函数没有对象大小（sizeof 只接受类型或变量）",
             tok->len, tok->loc);
  int ei = find_enum(p->prog, tok);
  if (ei >= 0)
    error_at(tok->loc, "sizeof(...) 的实参是 enum 常量 '%.*s'（值不是对象）—— 枚举常量按 int 存，请写 sizeof(int)",
             tok->len, tok->loc);
  error_at(tok->loc, "sizeof 里的 '%.*s' 未声明 —— sizeof(<标识符>) 只接受已声明的变量；"
                     "类型请写 sizeof(int) / sizeof(struct S)", tok->len, tok->loc);
  return 0;
}

                                                                  
                         
//@fn 1 36e60882e3504811e8e7a75ecae4611cbf3b4b5bc3991cbf884d85aff80dd6b1 #01526
static long long sizeof_type_bytes(Parser *p, Token *tt) {
  long long bytes;
  int sidx = -1;
  if (is_ident(tt, "void"))
    error_at(tt->loc, "sizeof(void) 没有意义：void 不是有值的类型 —— 要字节视图请用 sizeof(char*)"
                      "（指针恒 8 字节）");
  if (is_ident(tt, "ptr"))
    error_at(tt->loc, "sizeof(ptr) 没有意义：ptr 只是 api 返回类型的关键字 —— "
                      "指针请写 sizeof(int*)（指针恒 8 字节）");
  if (is_ident(tt, "struct")) {
    p->tok = tt->next;
    Token *sn = p->tok;
    if (sn->kind != TK_IDENT || is_keyword(sn))
      error_at(sn->loc, "sizeof 里 struct 后需跟结构体名（写法：sizeof(struct Point)）");
    sidx = find_struct(p->prog, sn);
    if (sidx < 0)
      error_at(sn->loc, "sizeof 里的结构体 '%.*s' 未定义 —— 请先写 struct %.*s { ... } 再用 sizeof"
                        "（要完整字段布局才能算大小）", sn->len, sn->loc, sn->len, sn->loc);
    p->tok = sn->next;
    bytes = sizeof_struct_size(p->prog, sidx);
  } else {
    int base = type_kw_of(tt);
    if (base < 0)
      error_at(tt->loc, "sizeof 括号里不是可识别的类型（可写 int / int_32 / int_64 / char / double / "
                        "uint_8 / uint_32 / uint_64 / struct 名，可加 * 或 [常量]）");
    p->tok = tt->next;
    bytes = ty_value_bytes(base);
  }
                                                  
  while (is_punct(p->tok, '*')) {
    p->tok = p->tok->next;
    bytes = 8;
  }
                                                        
  while (is_punct(p->tok, '[')) {
    Token *lb = p->tok;
    p->tok = p->tok->next;
    Token *cnt = p->tok;
    long long n = 0;
    if (!parse_const_int(p, &n))
      error_at(cnt->loc, "sizeof 的数组长度必须是编译期常量（字面量 / enum 常量 / 常量表达式）"
                         "——变量、函数调用、运行期量都不行（sizeof 在 parse 期就得算死）");
    if (n <= 0) error_at(cnt->loc, "sizeof 的数组长度须为正数（得到 %lld）", n);
    if (n > 2147483647LL)
      error_at(cnt->loc, "sizeof 的数组长度过大（%lld；上限 2147483647）", n);
    skip(p, ']');
    if (bytes > 0 && n > 2147483647LL / bytes)
      error_at(lb->loc, "sizeof 的结果超出 int 范围（2147483647）—— 数组类型太大了，"
                        "而 sizeof 的结果类型是 int");
    bytes *= n;
  }
  if (!is_punct(p->tok, ')'))
    error_at(p->tok->loc, "sizeof 的类型写法不对：期望 ')'（类型 = int / int_32 / int_64 / char / "
                          "double / uint_8 / uint_32 / uint_64 / struct 名，可加 * 或 [常量]）");
  return bytes;
}

                                               
//@fn 1 2028375ff2709cf1e9201464c23b4278833d7794b6bf7512185b1115909846e4 #01527
static Node *sizeof_expr(Parser *p) {
  Token *kw = p->tok;                       
  p->tok = p->tok->next;               
  Token *arg = p->tok->next;                                   
  p->tok = arg;
  long long bytes;
  bool type_form = arg->kind == TK_IDENT
      && (type_kw_of(arg) >= 0 || is_ident(arg, "struct")
          || is_ident(arg, "void") || is_ident(arg, "ptr"));
  if (type_form) {
    bytes = sizeof_type_bytes(p, arg);
  } else if (arg->kind == TK_IDENT && !is_keyword(arg) && is_punct(arg->next, ')')) {
    bytes = sizeof_var_bytes(p, arg);
    p->tok = arg->next;                         
  } else {
    error_at(arg->loc, "sizeof 只接受类型或变量名（sizeof(int) / sizeof(struct P) / sizeof(buf)）"
                       "——不接受表达式：sizeof(表达式) 在编译期拿不到对象大小");
    bytes = 0;
  }
  if (bytes > 2147483647LL)
    error_at(kw->loc, "sizeof 的结果 %lld 字节超出 int 范围（2147483647）—— sizeof 的结果类型是 int",
             bytes);
  skip(p, ')');
  Node *n = new_num((int)bytes);
  n->loc = kw->loc;
  return n;
}

                                     
//@fn 1 d5b4649b60edde46d1cc78d863c3aa8eed8db632fb9a35fa59b08f82296a4e34 #01528
static Node *primary(Parser *p) {
                                                       
                                                                      
  if (consume(p, '(')) {
    p->depth = p->depth + 1;
    if (p->depth > PARSE_MAX_DEPTH)
      error_at(p->tok->loc, "嵌套过深（上限 %d 层）：括号或语句块套得太深，请拆成变量/函数", PARSE_MAX_DEPTH);
    Node *n = expr(p);
    skip(p, ')');
    p->depth = p->depth - 1;
    return n;
  }
  if (p->tok->kind == TK_NUM) {
    Node *n = new_num(p->tok->val);
    p->tok = p->tok->next;
    return n;
  }
                                                                           
  if (p->tok->kind == TK_NUM64) {
    Node *n = new_node(ND_NUM64, NULL, NULL);
    n->lval = p->tok->lval;
    n->ty = TY_INT64;
    p->tok = p->tok->next;
    return n;
  }
                                                
  if (p->tok->kind == TK_DBL) {
    Node *n = new_node(ND_DBL, NULL, NULL);
    n->dval = p->tok->dval;
    n->ty = TY_DOUBLE;
    p->tok = p->tok->next;
    return n;
  }
                                                      
  if (p->tok->kind == TK_STR) {
    Node *n = new_node(ND_STR, NULL, NULL);
    n->str = p->tok->sval;
    n->str_len = p->tok->slen;
    p->tok = p->tok->next;
    return n;
  }
                                                                         
                                                                    
                                                         
  if (p->tok->kind == TK_IDENT && is_ident(p->tok, "to_int")
      && p->tok->next && is_punct(p->tok->next, '(')) {
    p->tok = p->tok->next;
    p->tok = p->tok->next;                     
                                                                
                                                                
                                                                  
                                                                   
                                                          
    Node *arg = expr(p);
    Node *in = expr_is_dbl(arg) ? arg : widen_dbl(arg);
    skip(p, ')');
    return new_node(ND_D2I, in, NULL);
  }
                                                                  
                                                   
                                                               
                                                          
                                                       
  if (p->tok->kind == TK_IDENT && is_ident(p->tok, "to_int32")
      && p->tok->next && is_punct(p->tok->next, '(')) {
    Token *kw = p->tok;
    p->tok = p->tok->next;
    p->tok = p->tok->next;                     
    Node *arg = expr(p);
    skip(p, ')');
    if (!expr_is_i64(arg))
      error_at(kw->loc, "to_int32(...) 只用于 64 位整数（int_64/uint_64）→ int 的显式收窄"
                        "（实参已经是 32 位：不必转）");
    Node *c = new_node(ND_L2I, arg, NULL);
    c->ty = TY_INT;
    return c;
  }
  if (p->tok->kind == TK_IDENT && is_ident(p->tok, "to_int64")
      && p->tok->next && is_punct(p->tok->next, '(')) {
    p->tok = p->tok->next;
    p->tok = p->tok->next;                     
    Node *arg = expr(p);
    skip(p, ')');
    if (expr_is_dbl(arg))
      error_at(p->tok->loc, "to_int64(...) 不支持 double（两者互转只走显式转型）");
    return widen_i64(arg);
  }
                                                   
                                                                        
                                                       
  if (p->tok->kind == TK_IDENT && is_ident(p->tok, "sizeof")) {
    if (p->tok->next && is_punct(p->tok->next, '('))
      return sizeof_expr(p);
                                                         
    if (!find_lvar(p, p->tok) && find_global(p->prog, p->tok) < 0)
      error_at(p->tok->loc, "sizeof 需要括号：sizeof(int) / sizeof(struct S) / sizeof(变量名)");
  }
                                                                 
                                                          
                                                                    
  if (is_str_call(p->tok))
    str_ctx_error(p->tok->loc);
  if (p->tok->kind == TK_IDENT) {
                                                             
    if (is_ident(p->tok, "new")) {
      p->tok = p->tok->next;
                                                                             
                                                       
      if (type_kw_of(p->tok) >= 0 && type_kw_of(p->tok) != TY_INT)
        error_at(p->tok->loc, "'new %s' 暂不支持（v1.7.0 P0 边界）——"
                              "堆上要 64 位可以 new int（负载 8 字节）再用 %s * 承接",
                 ty_name(type_kw_of(p->tok)), ty_name(type_kw_of(p->tok)));
      if (!is_ident(p->tok, "int"))
        error_at(p->tok->loc, "'new' 暂支持 'new int'（结构体/数组 new 后续版本）");
      p->tok = p->tok->next;
      if (is_punct(p->tok, '['))
        error_at(p->tok->loc, "数组 new 暂不支持（v0.9 单对象 new int）");
      if (p->prog->api_alloc < 0)
        error_at(p->tok->loc, "内部错误：'new' 需要内置 VirtualAlloc 登记");
      Node *n = new_node(ND_NEW, NULL, NULL);
      n->api_index = p->prog->api_alloc;
      n->val = 8;                 
      return n;
    }
    if (is_keyword(p->tok))
      error_at(p->tok->loc, "意外的关键字 '%.*s'", p->tok->len, p->tok->loc);
    bool paren = p->tok->next && is_punct(p->tok->next, '(');
                 
    LVar *v = find_lvar(p, p->tok);
    if (v) {
      if (paren) {
                                                 
        if (v->ty != TY_FUNCPTR)
          error_at(p->tok->loc, "变量 '%.*s' 不可调用（它不是函数指针；函数指针用 int (*fp)(int) 声明）",
                   p->tok->len, p->tok->loc);
        return parse_indirect_call(p, v);
      }
      Node *n = new_var_node(v->offset, v->is_ref, v->ty, v->struct_idx, v->elem_ty);
      n->loc = p->tok->loc;                                                   
      n->is_own = v->is_own;                                   
      n->is_share = v->is_share;
      n->fn_sig = v->fn_sig;                                   
      p->tok = p->tok->next;
      return n;
    }
                                             
    int gi = find_global(p->prog, p->tok);
    if (gi >= 0) {
      GlobalVar *gv = &p->prog->globals[gi];
      Token *gnm = p->tok;
                                                          
      if (paren) {
        if (gv->ty != TY_FUNCPTR)
          error_at(gnm->loc, "全局变量 '%.*s' 不可调用（它不是函数指针；函数指针用 int (*fp)(int) 声明）",
                   gnm->len, gnm->loc);
        Node *target = new_global_node(gi, gv);
        target->fn_sig = gv->fn_sig;
        p->tok = p->tok->next;
        return parse_indirect_call_core(p, target, gv->fn_sig, gnm);
      }
      Node *n = new_global_node(gi, gv);
      p->tok = p->tok->next;
      return n;
    }
                                               
    int ei = find_enum(p->prog, p->tok);
    if (ei >= 0) {
      Node *n = new_num(p->prog->enums[ei].value);
      n->loc = p->tok->loc;
      p->tok = p->tok->next;
      return n;
    }
                                     
    int fi = find_func(p->prog, p->tok);
    if (fi >= 0) {
      FuncDef *fn = &p->prog->funcs[fi];
      if (!paren)
        error_at(p->tok->loc, "函数 '%.*s' 需带括号调用", p->tok->len, p->tok->loc);
      char *fn_loc = p->tok->loc;                                   
      p->tok = p->tok->next;          
      skip(p, '(');
                                                                  
                                                       
                                             
                                                                 
                                                              
      return call_finish(p, fn, fi, NULL, 0, fn_loc);
    }
                                               
    int ai = find_api(p->prog, p->tok);
    if (ai >= 0) {
      ApiDef *a = &p->prog->apis[ai];
      if (!paren)
        error_at(p->tok->loc, "API '%.*s' 需带括号调用", p->tok->len, p->tok->loc);
      char *fn_loc = p->tok->loc;                                   
      p->tok = p->tok->next;
      skip(p, '(');
      Node *head = NULL;
      Node **cur = &head;
      int nargs = 0;
      if (!is_punct(p->tok, ')')) {
        for (;;) {
          if (nargs >= a->nargs)
            error_at(p->tok->loc, "实参个数超过 API 声明（%d 个）", a->nargs);
          Node *arg = assign(p);
          if (arg->kind == ND_VAR && (arg->is_own || arg->is_share))
            error_at(p->tok->loc, "own/share 指针不能作实参（所有权语义，拷贝初始化专属 v0.9）");
                                                                                        
                                          
                                                                          
                                                                       
                                                          
                                                                    
                                                            
          int pty = (nargs < API_MAX_ARGS) ? a->param_ty[nargs] : TY_INT;
          if (pty == TY_DOUBLE) {
                                                                                 
            arg = widen_dbl(arg);
          } else if (pty == TY_PTR) {
            if (expr_is_i64(arg))
              error_at(p->tok->loc, "这个 API 形参声明的是 ptr（64 位地址/句柄）——64 位整数（%s）不能当地址传"
                                    "（地址 ≠ 整数）：要传地址请用指针/&变量，要传数值请把形参改成 int_64",
                       ty_name(expr_ty_of(arg)));
            else if (is_dbl_node(arg))
              error_at(p->tok->loc, "这个 API 形参声明的是 ptr——double 实参会走 XMM 通道，声明与实参必须一致");
          } else if (ty_is64(pty)) {
            if (expr_is_dbl(arg))
              error_at(p->tok->loc, "这个 API 形参声明的是 %s——double 实参不支持（两者互转只走显式转型），"
                                    "请先写出显式转型再传", ty_name(pty));
                                                         
            arg = parse_is_addr_value(arg) ? arg : expr_widen_to64(arg, ty_uns(pty));
          } else {
                                                         
            if (expr_is_i64(arg))
              error_at(p->tok->loc, "这个 API 形参声明的是 %s——64 位整数（%s）实参会被静默截断高 32 位："
                                    "请先显式收窄（(int) 转型），或把 api 声明改成 %s",
                       ty_name(pty), ty_name(expr_ty_of(arg)), ty_name(expr_ty_of(arg)));
            if (is_dbl_node(arg))
              error_at(p->tok->loc, "这个 API 参数声明的是 int——double 实参会走 XMM 通道，声明与实参必须一致");
          }
          *cur = arg;
          cur = &arg->next;
          nargs++;
          if (!consume(p, ',')) break;
        }
      }
      skip(p, ')');
      Node *call = new_node(ND_APICALL, NULL, head);
      call->api_index = ai;
      call->nargs = nargs;
      call->is_void = a->ret_void;
      call->ty = a->ret_ty;                                                
      call->loc = fn_loc;                      
      return call;
    }
    error_at(p->tok->loc, "使用了未声明的变量 '%.*s'", p->tok->len, p->tok->loc);
  }
  error_at(p->tok->loc, "期望数字/变量/'('，得到 '%.*s'", p->tok->len, p->tok->loc);
  return NULL;
}

                    
                                    
typedef struct { char *file; char *name; } ModDecl;
static ModDecl g_mods[32];
static int g_nmods = 0;

//@fn 1 7c16cc56fa9f196547dee0dcc7e3dde181bff1d6324c1475eb58d1878234fe70 #01529
static const char *mod_of_loc(char *loc) {
  int fi = src_file_index_of(loc);
  char *fn = src_file_name(fi);
  if (!fn) return NULL;
  for (int i = 0; i < g_nmods; i++)
    if (strcmp(g_mods[i].file, fn) == 0) return g_mods[i].name;
  return NULL;
}

//@fn 1 36157f4810428a975f17ab7c1c909181ba6c2a6dcdc67d338bdf4232ead67d83 #01530
static char *qual_name(Token *name) {
  const char *m = mod_of_loc(name->loc);
  if (!m || is_ident(name, "main")) {
    char *s = malloc((size_t)name->len + 1);
    memcpy(s, name->loc, (size_t)name->len);
    s[name->len] = '\0';
    return s;
  }
  int ml = (int)strlen(m);
  char *s = malloc((size_t)ml + 2 + (size_t)name->len + 1);
  memcpy(s, m, (size_t)ml);
  s[ml] = ':'; s[ml + 1] = ':';
  memcpy(s + ml + 2, name->loc, (size_t)name->len);
  s[ml + 2 + name->len] = '\0';
  return s;
}

//@fn 1 175670f99eeac0f3d0915fb4ccf5a445266425258d326b291c96f8668f5a3ed0 #01531
static int find_func_exact(Program *prog, const char *s, int len) {
  for (int i = 0; i < prog->nfuncs; i++) {
    FuncDef *f = &prog->funcs[i];
    if ((int)strlen(f->name) == len && strncmp(f->name, s, (size_t)len) == 0)
      return i;
  }
  return -1;
}

//@fn 1 ab8de28d433d41ac8ce1bd9bf018d2e266045879fb0fdaba262d3a082a35af73 #01532
static int find_func(Program *prog, Token *tok) {
  const char *m = mod_of_loc(tok->loc);
  if (m) {
    int ml = (int)strlen(m);
    char buf[1024];
    if (ml + 2 + tok->len < (int)sizeof(buf)) {
      memcpy(buf, m, (size_t)ml);
      buf[ml] = ':'; buf[ml + 1] = ':';
      memcpy(buf + ml + 2, tok->loc, (size_t)tok->len);
      int r = find_func_exact(prog, buf, ml + 2 + tok->len);
      if (r >= 0) return r;
    }
  }
  return find_func_exact(prog, tok->loc, tok->len);
}

//@fn 1 8c348080cc9194ee41d101a850f5a5e2efddf35892af6b8e1ee51f25b757e88f #01533
static void collect_modules(Token *tok) {
  g_nmods = 0;
  int depth = 0;
  for (Token *t = tok; t->kind != TK_EOF; t = t->next) {
    if (is_punct(t, '{')) { depth++; continue; }
    if (is_punct(t, '}')) { depth--; continue; }
    if (depth == 0 && is_ident(t, "module") && t->next
        && t->next->kind == TK_IDENT && is_punct(t->next->next, ';')) {
      Token *nm = t->next;
      char *fn = src_file_name(src_file_index_of(t->loc));
      if (!fn) continue;
      char *mn = malloc((size_t)nm->len + 1);
      memcpy(mn, nm->loc, (size_t)nm->len);
      mn[nm->len] = '\0';
      int seen = 0;
      for (int i = 0; i < g_nmods; i++) {
        if (strcmp(g_mods[i].name, mn) == 0 && strcmp(g_mods[i].file, fn) != 0)
          error_at(nm->loc, "模块名 '%.*s' 已在其他文件声明", nm->len, nm->loc);
        if (strcmp(g_mods[i].file, fn) == 0) seen = 1;
      }
      if (!seen && g_nmods < 32) {
        char *fc = malloc(strlen(fn) + 1);
        strcpy(fc, fn);
        g_mods[g_nmods].file = fc;
        g_mods[g_nmods].name = mn;
        g_nmods++;
      }
    }
  }
}

                                            
                                              
                                                           
                                    
                                             
                                                                            
                                           
                                                    
                                                         
//@fn 1 b4d3b665bacdf3e9ef6e9ff9253a1259545802eb775a29bf984f7646cc4e32d1 #01534
static int find_func_by_name(Program *prog, const char *name) {
  Token tmp;
  tmp.loc = (char *)name;
  tmp.len = (int)strlen(name);
  return find_func(prog, &tmp);
}

                                                                                    
//@fn 1 31729f3f4cd8743e9c60585ad4e6050234edb2a7c3cee4c31377d5b95acccde8 #01535
static int seg_print_kind(Parser *p, Token *s0, Node *n) {
                                                                                 
                                                       
                                                     
  if (expr_is_dbl(n)) return 3;
                                                                     
                                                     
                                                                 
  if (expr_is_u64(n)) return 6;
  if (expr_is_u32(n) || expr_ty_of(n) == TY_UINT8) return 5;
                                                                          
                                                             
  if (expr_is_i64(n)) return 4;
  switch (n->kind) {
  case ND_STR: return 0;             
  case ND_NUM: return 2;                                            
  case ND_VAR:
    if (n->ty == TY_ARR) {
      if (n->elem_ty == TY_CHAR) return 0;                               
      error_at(s0->loc, "int 数组不能整体打印（逐元素 print([a[i]])）");
    }
    if (n->ty == TY_PTR) {
      if (n->elem_ty == TY_CHAR) return 0;           
      error_at(s0->loc, "该指针暂不支持直接打印（仅 char* 串可用；int*/struct* = 已知边界）");
    }
    if (n->ty == TY_CHAR) return 1;                         
    if (n->ty == TY_INT) return 2;
    if (n->ty == TY_FUNCPTR)
      error_at(s0->loc, "函数指针不能直接打印（它存的是代码地址，不是可显示的数值）");
    error_at(s0->loc, "struct 变量不能整体打印（逐字段 print([s.x])）");
  case ND_CALL:
    if (n->ty == TY_PTR) {
      if (n->elem_ty == TY_CHAR) return 0;                  
      error_at(s0->loc, "该指针返回暂不支持直接打印（仅 char* 串可用）");
    }
    if (n->ty == TY_CHAR) return 1;
    return 2;                                         
  case ND_DEREF:
    if (n->ty == TY_CHAR) return 1;                                     
    if (n->ty == TY_INT) return 2;
                                                                              
                                        
    if (n->ty == TY_PTR && n->elem_ty == TY_CHAR) return 0;
    if (n->ty == TY_PTR) error_at(s0->loc, "指针字段/指针解引用结果暂不支持直接打印");
    return 2;
  case ND_NEW:
    error_at(s0->loc, "new 地址不能直接打印（先由 own/share 接管或存变量）");
  case ND_ADDR:
    error_at(s0->loc, "地址值（&x）暂不支持直接打印（64 位，起步边界）");
  case ND_CAST:
                                                             
    if (n->ty == TY_PTR) {
      if (n->elem_ty == TY_CHAR) return 0;                    
      error_at(s0->loc, "指针转型结果暂不支持直接打印（仅 char* 串可用）");
    }
    if (n->ty == TY_CHAR) return 1;                         
    return 2;                                              
  default:
    return 2;                                  
  }
}

                                         
//@fn 1 f29b57d8619795192f42126f6e812e847f503e634b76e49686c0619d852a37da #01536
static Node *print_seg_call(Parser *p, Token *s0, Node *seg) {
  int k = seg_print_kind(p, s0, seg);
  const char *fn = (k == 0) ? "_flint_out_str"
                 : (k == 1) ? "_flint_out_char"
                 : (k == 3) ? "_flint_out_dbl"
                 : (k == 4) ? "_flint_out_i64"
                 : (k == 5) ? "_flint_out_u32"
                 : (k == 6) ? "_flint_out_u64"
                            : "_flint_out_int";
  int fi = find_func_by_name(p->prog, fn);
  if (fi < 0)
    error_at(s0->loc, "内部错误：print 需要内置输出函数 %s（编译器注入缺失）", fn);
  Node *call = new_node(ND_CALL, NULL, seg);
  call->func_index = fi;
  call->nargs = 1;
  call->ty = TY_INT;                        
  call->loc = s0->loc;
  return call;
}

                                                         
                                                                
                                                                          
                                                                        
                                                 
                                                                                                   
                                                         
                                                                       
                                                                    
                                                                   
                                  
                                                                           
                                                   
                                                          
//@fn 1 238225141a62f862d04b669f506b5bc4771b2b0ace8afdba35d372bee5c6b2d7 #01537
static bool is_str_call(Token *t) {
  if (is_ident(t, "str") && t->next && is_punct(t->next, '(')
      && t->next->next && is_punct(t->next->next, '['))
    return true;
                                                                
                                                           
  if (is_ident(t, "str_into") && t->next && is_punct(t->next, '('))
    return true;
  return false;
}

                                             
//@fn 1 da94da7a8bbadea50013d621ebd6be7c4f111c7648702e40a44458a7d5948a2f #01538
static void str_ctx_error(char *loc) {
  error_at(loc, "str([...]) 只在 ① 指针变量声明初始化（char *s = str([...]);）"
                "② 赋值语句右值（s = str([...]);，左值是 char*/int* 变量）"
                "③ 指针返回函数的 return 值 —— 这 3 个位置、且作整个右值可用；"
                "本处不支持（不能作 print 段/实参/条件/算术的一部分，不能嵌套，也不能当语句丢弃）");
}

                                                               
                                                                 
//@fn 1 dbc37e43a781397b3f7acbffb78df82a15662cb8dc7b7b8d0ce206f9b4b52583 #01539
static int int_dec_len(int v) {
  long long x = v;
  int n = 1;
  if (x < 0) { n = 2; x = -x; }
  while (x >= 10) { x /= 10; n++; }
  return n;
}

                                                                         
//@fn 1 dc8352afb0a75380aedf8fee4e2e7db2ffcf84d5282037e765dfa3f2a5783fe0 #01540
static Node *str_put_call(Parser *p, Token *s0, Node *seg) {
  int k = seg_print_kind(p, s0, seg);
  const char *fn = (k == 0) ? "_flint_str_put_str"
                 : (k == 1) ? "_flint_str_put_char"
                 : (k == 3) ? "_flint_str_put_dbl"
                 : (k == 4) ? "_flint_str_put_i64"
                 : (k == 5) ? "_flint_str_put_u32"
                 : (k == 6) ? "_flint_str_put_u64"
                            : "_flint_str_put_int";
  int fi = find_func_by_name(p->prog, fn);
  if (fi < 0)
    error_at(s0->loc, "内部错误：str 需要内置缓冲函数 %s（编译器注入缺失）", fn);
  Node *call = new_node(ND_CALL, NULL, seg);
  call->func_index = fi;
  call->nargs = 1;
  call->ty = TY_INT;                                                          
  call->loc = s0->loc;
  return call;
}

                                                                      
                                                         
                                                                   
                                                         
                                                 
                                                        
                                                            
//@fn 1 b82438b9f5fdb817bbe8abb1334ee5c4b288dad9d02f4386bfb5081c3ddcf380 #01541
static bool at_endl_seg(Parser *p) {
  if (p->tok->kind != TK_IDENT || p->tok->len != 4) return false;
  if (strncmp(p->tok->loc, "endl", 4) != 0) return false;
  Token *nx = p->tok->next;
  return nx && (is_punct(nx, ',') || is_punct(nx, ']'));
}
//@fn 1 6285458a1d264dbef91c070c502681fe55f07c65fe5a9d2d26d17fe640282224 #01542
static Node *endl_seg_node(Parser *p) {
  Token *t = p->tok;
  p->tok = p->tok->next;                          
  Node *n = new_node(ND_STR, NULL, NULL);
  n->str = strdup("\n");
  n->str_len = 1;
  n->loc = t->loc;
  return n;
}

                                                                   
                                                              
                         
//@fn 1 24277396d3d6aa9ce140c966be0585e3f9fe6fd7bdf39a0dedb2fb28f763b828 #01543
static Node *str_parse_body(Parser *p, Node **cur) {
  Token *kw = p->tok;
  bool into = is_ident(kw, "str_into");                                      
  p->tok = p->tok->next;                      
  skip(p, '(');
  Node *dst = NULL;
  Node *cap = NULL;
  if (into) {
                                               
                                                                   
                                                     
    Token *dtok = p->tok;
    dst = assign(p);
    skip(p, ',');
    if (is_punct(p->tok, '[')) {
      LVar *dv = (dtok->kind == TK_IDENT) ? find_lvar(p, dtok) : NULL;
      if (!dv || dv->ty != TY_ARR)
        error_at(dtok->loc, "str_into(dst, [...]) 的 dst 必须是本函数里声明的数组（char buf[N];）—— "
                            "dst 是指针或表达式时请用三参数形态 str_into(dst, cap, [...])");
      cap = new_node(ND_NUM, NULL, NULL);
      cap->val = ty_arr_stride(dv->elem_ty) * dv->arr_len;
      cap->loc = dtok->loc;
    } else {
      cap = assign(p);
      skip(p, ',');
    }
  }
  skip(p, '[');
  int fb = find_func_by_name(p->prog, "_flint_str_begin");
  if (fb < 0)
    error_at(kw->loc, "内部错误：str 需要内置缓冲函数 _flint_str_begin（编译器注入缺失）");
  Node *b = new_node(ND_CALL, NULL, NULL);
  b->func_index = fb;
  b->nargs = 0;
  b->ty = TY_PTR;                               
  b->elem_ty = TY_CHAR;
  b->loc = kw->loc;
  *cur = (*cur)->next = new_node(ND_EXPR_STMT, b, NULL);
  int lit_total = 0;                                                     
  bool lit_ok = true;
  while (!is_punct(p->tok, ']')) {
    if (p->tok->kind == TK_EOF) error_at(p->tok->loc, "str 段列表缺少 ']'");
    if (is_str_call(p->tok)) str_ctx_error(p->tok->loc);                           
    Token *s0 = p->tok;
    Node *seg = at_endl_seg(p) ? endl_seg_node(p) : assign(p);                                                     
    if (flint_safe_mode && subtree_has_new(seg))
      error_at(s0->loc, "安全模式（-safe）：str 段内 new 会泄漏（先由 own/share 接管再拼）");
    if (seg->kind == ND_STR) lit_total += seg->str_len;
    else if (seg->kind == ND_NUM) lit_total += int_dec_len(seg->val);
    else lit_ok = false;
    Node *put = str_put_call(p, s0, seg);
    *cur = (*cur)->next = new_node(ND_EXPR_STMT, put, NULL);
    if (!consume(p, ',')) {
      if (!is_punct(p->tok, ']'))
        error_at(p->tok->loc, "str 段之间用 ',' 分隔，段列表以 ']' 结束");
      break;
    }
  }
  p->tok = p->tok->next;         
  if (is_punct(p->tok, ','))
    error_at(p->tok->loc, "str([...]) 不接受 print 的第二参（换行标志 0|1）——要换行请用 print([...], 1)；"
                          "str 的产物是 char*，本身没有'换行'这回事");
  skip(p, ')');
  if (lit_ok && lit_total > FLINT_STRBUF_CAP - 1)
    error_at(kw->loc, "str([...]) 的段全是字面量、总长 %d 字节 > 缓冲上限 %d 字节 —— 编译期直接拦下"
                      "（运行期超限同样是响亮失败：str() 返回 0，绝不静默截断）",
             lit_total, FLINT_STRBUF_CAP - 1);
  int fe = find_func_by_name(p->prog, into ? "_flint_str_end_to" : "_flint_str_end");
  if (fe < 0)
    error_at(kw->loc, "内部错误：str 需要内置缓冲函数 %s（编译器注入缺失）",
             into ? "_flint_str_end_to" : "_flint_str_end");
  Node *end = new_node(ND_CALL, NULL, dst);
  end->func_index = fe;
  if (into) {
                                                 
    dst->next = cap;
    cap->next = NULL;
    end->nargs = 2;
  } else {
    end->nargs = 0;
  }
  end->ty = TY_PTR;                                 
  end->elem_ty = TY_CHAR;
  end->loc = kw->loc;
  return end;
}

                                                                   
//@fn 1 fefb90e422babedb545978fc4de9532f6953147426f18354cab65a83c7e7eb6c #01544
static void str_decl_init(Parser *p, Node **cur, Node *var, Token *name) {
  Node *end = str_parse_body(p, cur);
  Node *asgn = new_node(ND_ASSIGN, var, end);
  asgn->loc = name->loc;
  *cur = (*cur)->next = new_node(ND_EXPR_STMT, asgn, NULL);
}

                                                                     
//@fn 1 4e02f49529e3d9d92c4f045f025e8edc42f2551c4833e3e37ebf8712b1cbf12b #01545
static Node *str_assign_stmt(Parser *p) {
  Token *nm = p->tok;
  LVar *v = find_lvar(p, nm);
  if (!v)
    error_at(nm->loc, "str([...]) 的赋值左值 '%.*s' 未声明——要先声明指针（char *s;）再 s = str([...]);",
             nm->len, nm->loc);
  if (v->ty != TY_PTR)
    error_at(nm->loc, "str([...]) 只能赋给 char*/int* 指针变量（'%.*s' 不是指针）——"
                      "它只在 ① 指针变量声明初始化 ② 赋值语句右值 ③ 指针返回函数的 return 值 可用",
             nm->len, nm->loc);
  if (v->is_own || v->is_share)
    error_at(nm->loc, "own/share 指针不能重新赋值（所有权由声明初始化 + 出口自动释放管理）");
  p->tok = p->tok->next;          
  skip(p, '=');
  Node *lhs = new_var_node(v->offset, v->is_ref, v->ty, v->struct_idx, v->elem_ty);
  lhs->is_own = v->is_own;
  lhs->is_share = v->is_share;
  Node head = {0};
  Node *cur = &head;
  Node *end = str_parse_body(p, &cur);
  Node *asgn = new_node(ND_ASSIGN, lhs, end);
  asgn->loc = nm->loc;
  cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
  skip(p, ';');
  return block_of(head.next);
}

                                      
//@fn 1 391fee2209a31f1ae63fa44d7b45db5965563163974ca88a02ecc861bf45fdac #01546
static Node *str_return_stmt(Parser *p) {
  Node head = {0};
  Node *cur = &head;
  Node *end = str_parse_body(p, &cur);
  cur = cur->next = new_node(ND_RETURN, end, NULL);
  skip(p, ';');
  return block_of(head.next);
}

                               
                                
                                  
                    
                                      
                                                      
                                      
                                                       
                                                            
                                                     
//@fn 1 b0dc6c11114ba2d8de6f54a15e4690954e8f7baa9dcc92465949db52031d32d6 #01547
static Node *try_stmt(Parser *p) {
  Token *kw = p->tok;
  p->tok = p->tok->next;           

  if (p->tok->kind != TK_IDENT || is_keyword(p->tok))
    error_at(p->tok->loc, "try 的形态是 `try <变量> = <表达式>;`（try 后必须是变量名）");
  Token *vn = p->tok;
  LVar *v = find_lvar(p, vn);
  if (!v)
    error_at(vn->loc, "try 的目标变量 '%.*s' 未声明（先在本函数里声明，如 int err = 0;）",
             vn->len, vn->loc);
  if (!(p->tok->next && is_punct(p->tok->next, '=')))
    error_at(p->tok->loc, "try 的形态是 `try <变量> = <表达式>;`（左值只能是单个变量，"
                          "不能是 a[i] / s.x —— 那样会被求值两次）");
  if (v->ty == TY_ARR || v->ty == TY_STRUCT || v->ty == TY_PTR || v->ty == TY_DOUBLE
      || v->ty == TY_FUNCPTR || ty_is64(v->ty))
    error_at(vn->loc, "try 的目标变量必须是 32 位整数（int / int_32 / char / uint_8 / uint_32；"
                      "错误码是 int，不接受 %s —— 64 位值 return 给 int 函数会静默截断）",
             ty_name(v->ty));
  if (p->fn_ret_void)
    error_at(kw->loc, "void 函数里不能用 try（没有返回值可带错误码）");
  if (p->fn_ret_ty != TY_INT)
    error_at(kw->loc, "try 只能用在返回 int 的函数里（本函数返回 %s；错误码约定是 int）",
             ty_name(p->fn_ret_ty));

  p->tok = p->tok->next->next;                        
  Node *rhs = assign(p);
  skip(p, ';');

                                      
  Node *lhs1 = new_var_node(v->offset, v->is_ref, v->ty, v->struct_idx, v->elem_ty);
  lhs1->loc = vn->loc;
  Node *asgn = new_node(ND_ASSIGN, lhs1, rhs);

  Node *lhs2 = new_var_node(v->offset, v->is_ref, v->ty, v->struct_idx, v->elem_ty);
  lhs2->loc = vn->loc;
  Node *zero = new_node(ND_NUM, NULL, NULL);
  zero->val = 0;
  zero->loc = vn->loc;
  Node *cond = new_node(ND_NE, lhs2, zero);
  cond->ty = TY_INT;

  Node *lhs3 = new_var_node(v->offset, v->is_ref, v->ty, v->struct_idx, v->elem_ty);
  lhs3->loc = vn->loc;
  Node *ret = new_node(ND_RETURN, lhs3, NULL);
  ret->loc = vn->loc;

  Node *ifs = new_node(ND_IF, cond, ret);
  ifs->loc = kw->loc;

  Node head = {0};
  Node *cur = &head;
  cur = cur->next = new_node(ND_EXPR_STMT, asgn, NULL);
  cur = cur->next = ifs;
  return block_of(head.next);
}

//@fn 1 ddddb648bf09252352520941488cab18ac5c378b85376707fc8f7b5d8669c88b #01548
static Node *print_stmt(Parser *p) {
  p->tok = p->tok->next;           
  skip(p, '(');
  skip(p, '[');
  Node head = {0};
  Node *cur = &head;
  while (!is_punct(p->tok, ']')) {
    if (p->tok->kind == TK_EOF) error_at(p->tok->loc, "print 段列表缺少 ']'");
    Token *s0 = p->tok;
    Node *seg = at_endl_seg(p) ? endl_seg_node(p) : assign(p);                                        
    if (flint_safe_mode && subtree_has_new(seg))
      error_at(s0->loc, "安全模式（-safe）：print 段内 new 会泄漏（先由 own/share 接管再打印）");
    Node *call = print_seg_call(p, s0, seg);
    cur = cur->next = new_node(ND_EXPR_STMT, call, NULL);
    if (!consume(p, ',')) {
      if (!is_punct(p->tok, ']'))
        error_at(p->tok->loc, "print 段之间用 ',' 分隔，段列表以 ']' 结束");
      break;
    }
  }
  p->tok = p->tok->next;         
  if (consume(p, ',')) {
                                        
    Token *n0 = p->tok;
    Node *nl = assign(p);
    if (nl->kind != ND_NUM)
      error_at(n0->loc, "print 换行参数须为 0/1 常量（1 = 换行）；省略 = 不换行");
    if (nl->val != 0) {
      Node *nls = new_node(ND_STR, NULL, NULL);
      nls->str = strdup("\n");
      nls->str_len = 1;
      nls->loc = n0->loc;
      Node *c = new_node(ND_CALL, NULL, nls);
      c->func_index = find_func_by_name(p->prog, "_flint_out_str");
      if (c->func_index < 0)
        error_at(n0->loc, "内部错误：print 换行需要内置输出函数 _flint_out_str");
      c->nargs = 1;
      c->ty = TY_INT;
      c->loc = n0->loc;
      cur = cur->next = new_node(ND_EXPR_STMT, c, NULL);
    }
  }
  skip(p, ')');
  skip(p, ';');
  return block_of(head.next);
}

                                         
//@fn 1 e4613abed7f54f516ec5d869dd96fb28a95dbe816902ddd4b2480fdc1491a8cd #01549
static int find_struct(Program *prog, Token *tok) {
  const char *m = mod_of_loc(tok->loc);
  if (m) {
    int ml = (int)strlen(m);
    char buf[1024];
    if (ml + 2 + tok->len < (int)sizeof(buf)) {
      memcpy(buf, m, (size_t)ml);
      buf[ml] = ':'; buf[ml + 1] = ':';
      memcpy(buf + ml + 2, tok->loc, (size_t)tok->len);
      int need = ml + 2 + tok->len;
      for (int i = 0; i < prog->nstructs; i++)
        if ((int)strlen(prog->structs[i].name) == need
            && strncmp(prog->structs[i].name, buf, (size_t)need) == 0)
          return i;
    }
  }
  for (int i = 0; i < prog->nstructs; i++) {
    StructDef *s = &prog->structs[i];
    if ((int)strlen(s->name) == tok->len && strncmp(s->name, tok->loc, tok->len) == 0)
      return i;
  }
  return -1;
}

                                                              
                                                           
                                                      
//@fn 1 ceb2830b44b6125372ba0365ec4fd3a5328163790fea0102edf7a25ee70dbf53 #01550
static void parse_structdef(Parser *p, Program *prog) {
  p->tok = p->tok->next;              
  Token *name = p->tok;
  if (name->kind != TK_IDENT || is_keyword(name))
    error_at(name->loc, "struct 后需跟类型名");
  if (find_struct(prog, name) >= 0)
    error_at(name->loc, "结构体类型 '%.*s' 重复定义", name->len, name->loc);
  p->tok = p->tok->next;
  skip(p, '{');

  if (prog->nstructs == prog->structs_cap) {
    int cap = prog->structs_cap ? prog->structs_cap * 2 : 8;
    prog->structs = realloc(prog->structs, (size_t)cap * sizeof(StructDef));
    prog->structs_cap = cap;
  }
  StructDef *s = &prog->structs[prog->nstructs];
  memset(s, 0, sizeof(StructDef));
  s->name = qual_name(name);
  prog->nstructs++;

  int cur = 0;                                  
  bool has_ptr = false;                         
  int max_align = 1;                                                           
  while (!is_punct(p->tok, '}')) {
    if (p->tok->kind == TK_EOF) error_at(p->tok->loc, "结构体缺少右花括号 '}'");
                                                                      
                                                      
                                                 
                                                                     
                                                                  
                                    
                                                                  
                                                            
                                                                             
                                                          
    if (is_ident(p->tok, "struct")) {
      p->tok = p->tok->next;
      Token *sn = p->tok;
      if (sn->kind != TK_IDENT || is_keyword(sn))
        error_at(sn->loc, "struct 后需跟类型名");
      int fsid0 = find_struct(prog, sn);
      if (fsid0 < 0)
        error_at(sn->loc, "未定义的结构体类型 '%.*s'（struct 须先定义后使用；"
                          "嵌套值字段不做前向引用——请把内层定义挪到外层之前）", sn->len, sn->loc);
      p->tok = p->tok->next;
      bool fptr0 = is_punct(p->tok, '*');
      if (fptr0) p->tok = p->tok->next;
      Token *fn0 = p->tok;
      if (fn0->kind != TK_IDENT || is_keyword(fn0))
        error_at(fn0->loc, "期望字段名");
      if (s->nfields >= 128)
        error_at(fn0->loc, "结构体字段上限 128");
      for (int i = 0; i < s->nfields; i++)
        if ((int)strlen(s->fields[i].name) == fn0->len
            && strncmp(s->fields[i].name, fn0->loc, (size_t)fn0->len) == 0)
          error_at(fn0->loc, "字段 '%.*s' 重复", fn0->len, fn0->loc);
      p->tok = p->tok->next;
                                                                             
                                                                         
                                                                           
                                                                
                                                  
                                                            
      int fsarr = 0;                                      
      if (is_punct(p->tok, '[')) {
        if (fptr0)
          error_at(p->tok->loc, "struct 指针字段暂不支持数组形态（v2.3 边界）");
        p->tok = p->tok->next;
        Token *cnt0 = p->tok;
                                                                          
        long long fsv = 0;
        if (!parse_const_int(p, &fsv))
          error_at(cnt0->loc, "struct 数组字段长度须为正整数常量（字面量 / enum 常量 / 常量表达式）"
                              "——变量、函数调用、运行期量都不行（布局在 parse 期就得算死）");
        if (fsv <= 0)
          error_at(cnt0->loc, "struct 数组字段长度须为正整数常量（得到 %lld）", fsv);
        if (fsv > 2147483647LL)
          error_at(cnt0->loc, "struct 数组字段长度过大（%lld；上限 2147483647）", fsv);
        fsarr = (int)fsv;
        skip(p, ']');
        if (is_punct(p->tok, '['))
          error_at(p->tok->loc, "struct 数组字段只支持一维（`struct E es[N]`）——二维 "
                                "`struct E es[2][3]` 暂不支持；要二维请声明成一维 `es[2*3]` 自己算下标");
      }
      StructField *sf0 = &s->fields[s->nfields];
      sf0->name = malloc((size_t)fn0->len + 1);
      memcpy(sf0->name, fn0->loc, (size_t)fn0->len);
      sf0->name[fn0->len] = '\0';
      sf0->arr_len = fsarr > 0 ? fsarr : 1;
      if (fptr0) {
        sf0->ty = TY_PTR;
        sf0->elem = TY_INT;                                  
        sf0->sid = fsid0;
        sf0->offset = align_up(cur, 8);
        cur = sf0->offset + 8;
        has_ptr = true;
        if (max_align < 8) max_align = 8;
      } else {
                                                                    
                                                        
                                                                   
        if (fsid0 == prog->nstructs - 1)
          error_at(sn->loc, "结构体不能把自身作为值字段（`struct %s { struct %s ... }` 尺寸无穷）——"
                            "数组形态 `struct %s a[N]` 同样不行；自引用请写指针形态 `struct %s *next;`",
                   s->name, s->name, s->name, s->name);
        StructDef *in = &prog->structs[fsid0];
        int ialign = in->align > 0 ? in->align : 1;
        sf0->sid = fsid0;
        sf0->offset = align_up(cur, ialign);
        if (fsarr > 0) {
                                                            
          int stride = 8 * ((in->size + 7) / 8);
          long long end = (long long)sf0->offset + (long long)stride * fsarr;
          if (end > 0x7FFFFFFFLL)
            error_at(fn0->loc, "结构体字段 '%s' 过大（%d 个元素 × %d 字节）——结构体总长不能超过 2GB",
                     sf0->name, fsarr, stride);
          sf0->ty = TY_ARR;
          sf0->elem = TY_STRUCT;                        
          cur = (int)end;
        } else {
          sf0->ty = TY_STRUCT;
          sf0->elem = TY_INT;                                   
          cur = sf0->offset + in->size;
        }
        if (ialign > max_align) max_align = ialign;
      }
      s->nfields++;
      skip(p, ';');
      continue;
    }
                                                                            
    int fty0 = type_kw_of(p->tok);
    bool fi64 = ty_is64(fty0);                               
    bool fchar = ty_is8(fty0);                                              
    bool fdbl = (fty0 == TY_DOUBLE);
    bool fint = (fty0 == TY_INT || fty0 == TY_UINT32);
    if (!fchar && !fdbl && !fi64 && !fint)
      error_at(p->tok->loc, "结构体字段类型支持 char / int / int_64 / double / uint_8 / uint_32 / uint_64"
                            " / int* / char* / double* / 已定义 struct 的值或指针（v2.12）");
    p->tok = p->tok->next;
                                                                          
    if (is_punct(p->tok, '('))
      error_at(p->tok->loc, "结构体暂不支持函数指针字段（v1.3.2 边界）——"
                            "回调请存成局部函数指针变量，或把一个整数/地址字段 + 间接调用拆开写");
    bool fptr = consume(p, '*');                            
                                                      
                                                               
                                                                                
                                                                      
                                                
                                                     
                                                                  
                                                                               
    Token *fn = p->tok;
    if (fn->kind != TK_IDENT || is_keyword(fn))
      error_at(fn->loc, "期望字段名");
    if (s->nfields >= 128)
      error_at(fn->loc, "结构体字段上限 128");
    for (int i = 0; i < s->nfields; i++)
      if ((int)strlen(s->fields[i].name) == fn->len && strncmp(s->fields[i].name, fn->loc, fn->len) == 0)
        error_at(fn->loc, "字段 '%.*s' 重复", fn->len, fn->loc);
    p->tok = p->tok->next;
                                                                               
                                                                          
                                                                  
    int arr_len = 1;
    if (consume(p, '[')) {
      Token *cnt = p->tok;
                                                             
      long long fav = 0;
      if (!parse_const_int(p, &fav))
        error_at(cnt->loc, "数组字段长度须为正整数常量（字面量 / enum 常量 / 常量表达式）"
                           "——变量、函数调用、运行期量都不行（布局在 parse 期就得算死）");
      if (fav <= 0) error_at(cnt->loc, "数组字段长度须为正整数常量（得到 %lld）", fav);
      if (fav > 2147483647LL)
        error_at(cnt->loc, "数组字段长度过大（%lld；上限 2147483647）", fav);
      arr_len = (int)fav;
      skip(p, ']');
    }
                                                                      
                                                         
                                                             
    if (fptr && arr_len > 1)
      error_at(fn->loc, "struct 指针字段暂不支持数组形态（v2.3 边界）");
    StructField *f = &s->fields[s->nfields];
    f->sid = -1;                                                                          
    f->name = malloc((size_t)fn->len + 1);
    memcpy(f->name, fn->loc, (size_t)fn->len);
    f->name[fn->len] = '\0';
    f->arr_len = arr_len;
                                                 
                                                    
                                                                 
    int fbase = fty0;
    if (fptr) {
      f->ty = TY_PTR;
    } else if (arr_len > 1) {
      f->ty = TY_ARR;
    } else {
      f->ty = fbase;
    }
    f->elem = fptr ? fbase : fbase;
    int align = fptr ? 8 : (fchar ? 1 : (fdbl ? 8 : (fi64 ? 8 : 4)));
    int fsz = fptr ? 8 : (fchar ? 1 : (fdbl ? 8 : (fi64 ? 8 : 4)));
    if (arr_len > 1 && !fptr) fsz = arr_len * ty_arr_stride(f->elem);                       
    if (fptr) has_ptr = true;
    if (align > max_align) max_align = align;
    f->offset = align_up(cur, align);                                                 
    cur = f->offset + fsz;
    s->nfields++;
    skip(p, ';');
  }
  skip(p, '}');
  s->size = align_up(cur, has_ptr ? 8 : max_align);                                     
  s->align = has_ptr ? 8 : max_align;                                            
  if (s->nfields == 0) error_at(name->loc, "结构体不能为空");
}

                                         
                                                                       
                                                  
                                                         
                                                                    
                                               
                                                        
                                                        
                                               
//@fn 1 00039548a578a9296066c967d4393d8f8cab2e8dab54402968fac57d95cc4d91 #01551
static void preparse_enums(Token *tok, Program *prog) {
  Parser p = {0};
  p.tok = tok;
  p.prog = prog;
  int depth = 0;
  while (p.tok->kind != TK_EOF) {
    if (is_punct(p.tok, '{')) { depth++; p.tok = p.tok->next; continue; }
    if (is_punct(p.tok, '}')) { depth--; p.tok = p.tok->next; continue; }
    if (depth == 0 && is_ident(p.tok, "enum")) {
      Token *en = p.tok->next;
      if (en && en->kind == TK_IDENT && !is_keyword(en) && is_punct(en->next, '{')) {
        parse_enumdef(&p, prog);                                     
        continue;
      }
    }
    p.tok = p.tok->next;
  }
}

                                                      
                                                                            
                                                                                 
                               
                                                                   
                                                        
                                                    
                                                          
                                                                     
//@fn 1 dd769dfd642a458ab95d49b9faea9d7609c8d8a7ac0f1f460d8123a9a9f445aa #01552
static void preparse_structs(Token *tok, Program *prog) {
  Parser p = {0};
  p.tok = tok;
  p.prog = prog;
  p.next_offset = 8;                                                   
  int depth = 0;
  while (p.tok->kind != TK_EOF) {
    if (is_punct(p.tok, '{')) { depth++; p.tok = p.tok->next; continue; }
    if (is_punct(p.tok, '}')) { depth--; p.tok = p.tok->next; continue; }
    if (depth == 0 && is_ident(p.tok, "struct")) {
      Token *sn = p.tok->next;
      if (sn && sn->kind == TK_IDENT && !is_keyword(sn) && is_punct(sn->next, '{')) {
        parse_structdef(&p, prog);                            
        continue;
      }
    }
    p.tok = p.tok->next;
  }
}

                                       
                                       
//@fn 1 586e6722e16c3508733a373cd98224c0e829dab48f245f97ff0c3e2dc2613039 #01553
static void check_expr_void(Node *n) {
  if (!n) return;
  if (n->kind == ND_CALL || n->kind == ND_APICALL) {                       
    if (n->is_void) {
                                                                    
      if (n->loc) error_at(n->loc, "void 函数调用不能用于表达式或参数");
      error("void 函数调用不能用于表达式或参数");
    }
    for (Node *a = n->rhs; a; a = a->next) check_expr_void(a);
    return;
  }
  check_expr_void(n->lhs);
  check_expr_void(n->rhs);
  check_expr_void(n->els);                                      
}

//@fn 1 239f42b3e698b41f7f95552ef76be66fb43769fc2645c5f4688509de4eae574c #01554
static void check_stmt_void(Node *n) {
  if (!n) return;
  switch (n->kind) {
    case ND_EXPR_STMT:
                                  
      if (n->lhs && (n->lhs->kind == ND_CALL || n->lhs->kind == ND_APICALL) && n->lhs->is_void) {
        for (Node *a = n->lhs->rhs; a; a = a->next) check_expr_void(a);
      } else {
        check_expr_void(n->lhs);
      }
      break;
    case ND_BLOCK:
      for (Node *s = n->rhs; s; s = s->next) check_stmt_void(s);
      break;
    case ND_RETURN:
      check_expr_void(n->lhs);
      break;
    case ND_IF:
      check_expr_void(n->lhs);          
      check_stmt_void(n->rhs);          
      check_stmt_void(n->els);          
      break;
    case ND_WHILE:
      check_expr_void(n->lhs);          
      check_stmt_void(n->rhs);          
      break;
    case ND_FOR:
      check_stmt_void(n->init);                        
      check_expr_void(n->cond);
      check_stmt_void(n->inc);                
      check_stmt_void(n->rhs);          
      break;
    case ND_SWITCH:                                                          
      check_expr_void(n->lhs);
      for (Node *s = n->rhs; s; s = s->next) check_stmt_void(s);
      break;
    default: break;
  }
}

                                             
                                
                                                
                                   
                                                                          
                                                   
                                                        
                                                       
//@fn 1 45aee81da9169c3373210afed79b36f5d94cc16f7870355fda49f02a1c7ac2f8 #01555
static void check_sret_calls(Parser *p, Node *n) {
  if (!n) return;
  if (n->kind == ND_CALL) {
    FuncDef *f = n->func_index >= 0 ? &p->prog->funcs[n->func_index] : NULL;
    if (f && f->ret_ty == TY_STRUCT && !n->sret_ok) {
      const char *sn = (f->ret_struct >= 0) ? p->prog->structs[f->ret_struct].name : "S";
      if (n->loc) error_at(n->loc,
        "struct 按值返回的函数 '%s' 的调用只能出现在两个位置："
        "① `struct %s v = %s(...);` / `v = %s(...);` 的右值；"
        "② 按值返回 struct 的函数里的 `return %s(...);`。"
        "不能把结果塞进任意表达式（`%s(...).x` / f(%s(...)) / 参与运算 / 丢弃结果）——"
        "本语言没有 struct 整体值语义；请先赋给同类型 struct 变量再逐字段用",
        f->name, sn, f->name, f->name, f->name, f->name, f->name);
      error("struct 按值返回调用出现在不支持的位置（见上一条）");
    }
    for (Node *a = n->rhs; a; a = a->next) check_sret_calls(p, a);
    return;
  }
  check_sret_calls(p, n->lhs);
  check_sret_calls(p, n->rhs);
  check_sret_calls(p, n->els);
  check_sret_calls(p, n->init);
  check_sret_calls(p, n->cond);
  check_sret_calls(p, n->inc);
  check_sret_calls(p, n->next);
}

                                                      
                       
                                                   
                                                     
  
                                                                                
                                                               
                                                 
  
                                                             
                                                            
//@fn 1 33baa49e2deef45a0e95dc3c755bffb6a75eec1a85411f67d9c8447ca5b41746 #01556
static const uint8_t *parse_global_init(Token *t, int ty, int count, int esize,
                                        int *out_len) {
  uint8_t *bytes = calloc((size_t)(count > 0 ? count : 1) * 8, 1);
  int off = 0;
  bool braced = is_punct(t, '{');
  if (braced) t = t->next;                             
                                  
                                             
  for (int i = 0; braced ? (i < count) : (i == 0); i++) {
    if (braced) {
      if (is_punct(t, '}')) break;                                  
      if (i > 0) {
        if (!is_punct(t, ',')) error_at(t->loc, "全局数组初值里期望 ','（在元素 %d 之后）", i);
        t = t->next;
        if (is_punct(t, '}')) break;                  
      }
    }
    bool neg = false;
    if (is_punct(t, '-')) { neg = true; t = t->next; }
    else if (is_punct(t, '+')) t = t->next;
    bool isdbl = t->kind == TK_DBL;
                                                                
    if (t->kind != TK_NUM && t->kind != TK_DBL && t->kind != TK_NUM64)
      error_at(t->loc, "全局变量初值必须是编译期常量（只支持一个字面量，可带正负号）"
                       "——全局变量在程序启动前就写进 .data，不能依赖运行时才有的值");
    if (isdbl && ty != TY_DOUBLE)
      error_at(t->loc, "double 字面量不能作为整数全局变量的初值"
                       "（会静默截断小数）——请把全局变量声明成 double");
    if (!isdbl && ty == TY_DOUBLE)
      error_at(t->loc, "double 全局变量的初值必须是浮点字面量（如 1.5，而不是 1）"
                       "——写成整数会被当成整数位型读成 5e-324");
                                                           
                                       
    if (!isdbl && t->kind == TK_NUM64 && !ty_is64(ty))
      error_at(t->loc, "这个全局变量是 %s，初值却是 64 位字面量（会静默截断高 32 位："
                       "值超出范围的部分丢掉）——请把全局变量声明成 int_64 / uint_64", ty_name(ty));
    if (isdbl) {
      double d = t->dval;
      if (neg) d = -d;
      memcpy(bytes + off, &d, 8);
    } else {
      long long v = (t->kind == TK_NUM64) ? t->lval : (long long)t->val;
      if (neg) v = -v;
      if (ty_is8(ty)) {                                        
        if (v < -128 || v > 255)
          error_at(t->loc, "%s 全局变量初值 %lld 超出 0..255（字节类型）", ty_name(ty), v);
        bytes[off] = (uint8_t)v;
      } else if (ty_is64(ty)) {                                                     
        memcpy(bytes + off, &v, 8);
      } else {
        int iv = (int)v;
        memcpy(bytes + off, &iv, 4);
      }
    }
    off += esize;                                    
    t = t->next;
  }
  if (braced) {
    if (!is_punct(t, '}'))
      error_at(t->loc, "全局数组初值元素比声明长度多（声明 %d 个）", count);
    t = t->next;
  } else {
                                                          
                                                                       
                                                                                        
                                                                               
                                                                          
                                                           
                                                                            
    if (!is_punct(t, ',') && !is_punct(t, ';'))
      error_at(t->loc, "全局变量初值只支持一个字面量（可带正负号）——"
                       "这里多出来的 token 会被丢弃、初值就是错的（表达式不会被求值）；"
                       "要算表达式请挪进 main 里赋值（全局只写 int g; 再在 main 里 g = 0 - 1;）");
  }
  *out_len = off;
  return bytes;
}

                                                      
                                                
                         
//@fn 1 e6ddd0132a4ab85e02f2b239630bac72b225972a64f1011b8898ad72ad3bc9ee #01557
static Token *scan_declarator(Token *t) {
  while (is_punct(t, '*')) t = t->next;                    
  if (t->kind == TK_IDENT && !is_keyword(t)) t = t->next;        
  if (is_punct(t, '[')) {                                          
    while (t->kind != TK_EOF && !is_punct(t, ']')) t = t->next;
    if (t->kind != TK_EOF) t = t->next;
  }
  return t;
}

//@fn 1 66bf4fe5b7b6ef7f3d4a7eafea5dcb2a7a1ed8ced17271360589ef0b645fbffd #01558
static void collect_globals(Token *tok, Program *prog) {
  prog->globals = NULL;
  prog->nglobals = 0;
  prog->globals_cap = 0;
  prog->data_size = 0;
  int cur = 0;                                   
                                               
                                                     
                                                    
                                              
                                                                      
                                                                                   
                                          
                                                    
                                                       
  int depth = 0;               
  int pdepth = 0;                   
  for (Token *t = tok; t->kind != TK_EOF; t = t->next) {
                                                         
                                                                           
                                                           
                                                        
                                                                                   
                                                        
                                                                 
    if (depth == 0 && pdepth == 0 && t->kind == TK_IDENT && type_kw_of(t) >= 0) {
      Token *ft = t->next;
      bool fhead = false;
      if (is_punct(ft, '(') && is_punct(ft->next, '*')) fhead = true;
      if (is_punct(ft, '*') && is_punct(ft->next, '*') && is_punct(ft->next->next, '(')) fhead = true;
      if (fhead) {
        FuncSig fs;
        Token *fpn = NULL;
        int fsz = 0;
        Token *fpk = ft;
        while (is_punct(fpk, '*')) fpk = fpk->next;                                      
        int ret_ty0 = type_kw_of(t);
        Token *nt = parse_funcptr_decl(&fs, fpk, ret_ty0, ret_ty0, -1, false, &fpn, &fsz);
        int sigi = add_sig_prog(prog, fs);
        if (find_global(prog, fpn) >= 0)
          error_at(fpn->loc, "全局变量 '%.*s' 重复声明", fpn->len, fpn->loc);
        if (find_func(prog, fpn) >= 0)
          error_at(fpn->loc, "全局变量 '%.*s' 与同名函数冲突（读变量和调函数会分不清）",
                   fpn->len, fpn->loc);
        int fcnt = (fsz > 0) ? fsz : 1;
        long long ftot = 8LL * (long long)fcnt;
        if (ftot > (long long)FLINT_MAX_DATA)
          error_at(fpn->loc, "全局变量过大（%lld 字节）——.data 单节上限 %d 字节",
                   ftot, FLINT_MAX_DATA);
        if (prog->nglobals == prog->globals_cap) {
          prog->globals_cap = prog->globals_cap ? prog->globals_cap * 2 : 8;
          prog->globals = realloc(prog->globals,
                                  (size_t)prog->globals_cap * sizeof(GlobalVar));
          if (!prog->globals) error("内存不足（全局变量表）");
        }
        GlobalVar *gf = &prog->globals[prog->nglobals];
        memset(gf, 0, sizeof(GlobalVar));
        gf->name = qual_name(fpn);
        gf->len = (int)strlen(gf->name);
        gf->ty = (fsz > 0) ? TY_ARR : TY_FUNCPTR;
        gf->elem_ty = (fsz > 0) ? TY_FUNCPTR : TY_INT;
        gf->arr_len = fcnt;
        gf->struct_idx = -1;
        gf->fn_sig = sigi;
        gf->size = (int)ftot;
        gf->doff = align_up(cur, 8);
        gf->init_len = 0;
        cur = gf->doff + gf->size;
        if (cur > FLINT_MAX_DATA)
          error_at(fpn->loc, "全局变量总量超出 .data 单节上限（%d 字节）——第一版不开放多节 .data",
                   FLINT_MAX_DATA);
        prog->nglobals++;
                                                        
        while (nt && nt->kind != TK_EOF && !is_punct(nt, ';')) nt = nt->next;
        t = nt;
        continue;
      }
    }
    if (pdepth > 0) {                                                 
      if (is_punct(t, '(')) pdepth++;
      else if (is_punct(t, ')')) pdepth--;
      continue;
    }
    if (is_punct(t, '(')) { pdepth++; continue; }                 
    if (is_punct(t, '{')) { depth++; continue; }
    if (is_punct(t, '}')) { depth--; continue; }
    if (depth != 0) continue;                    
                                                       
    if (is_ident(t, "struct")) {
      Token *sn = t->next;
      Token *br = (sn && sn->kind == TK_IDENT && !is_keyword(sn)) ? sn->next : NULL;
      if (br && is_punct(br, '{')) {
        while (t->kind != TK_EOF && !is_punct(t, '}')) t = t->next;
        continue;                                                  
      }
    }
                  
    if (is_ident(t, "api")) {
      while (t->kind != TK_EOF && !is_punct(t, ';')) t = t->next;
      continue;
    }
                                                        
    int base_ty;
    bool is_struct_ty = false;
    int struct_sid = -1;                                                       
    int kw0 = type_kw_of(t);
    if (kw0 >= 0) { base_ty = kw0; t = t->next; }
    else if (is_ident(t, "struct")) {
                                                                         
      Token *sn = t->next;
      if (!sn || sn->kind != TK_IDENT || is_keyword(sn)) continue;
      struct_sid = find_struct(prog, sn);
      if (struct_sid < 0) {
        error_at(sn->loc, "未定义的结构体类型 '%.*s'（struct 须先定义后使用）", sn->len, sn->loc);
        t = sn->next;
        continue;                                                
      }
      is_struct_ty = true;
      base_ty = TY_INT;                                                  
      t = sn->next;
    }
    else continue;



                                                                            
                                                         
                                                          
                               
    for (;;) {
                           
      bool is_ptr = false;
      while (is_punct(t, '*')) { is_ptr = true; t = t->next; }

            
      if (t->kind != TK_IDENT || is_keyword(t)) break;
      Token *name = t;
      Token *after = name->next;

             
      int arr_len = -1;
      if (after && is_punct(after, '[')) {
        Token *sz = after->next;
                                                             
                                                             
        Parser gcp = {0};
        gcp.tok = sz;
        gcp.prog = prog;
        long long glen = 0;
        if (!sz) error_at(name->loc, "全局数组声明缺少长度");
        if (!parse_const_int(&gcp, &glen))
          error_at(sz->loc, "全局数组长度必须是正整数常量（字面量 / enum 常量 / 常量表达式）"
                            "——全局数组在 .data 里，长度编译期就得定；变量、函数调用都不行");
        if (glen <= 0) error_at(sz->loc, "全局数组长度必须为正（得到 %lld）", glen);
        if (glen > 2147483647LL)
          error_at(sz->loc, "全局数组长度过大（%lld；上限 2147483647）", glen);
        arr_len = (int)glen;
        Token *rb = gcp.tok;
        if (!rb || !is_punct(rb, ']')) error_at(sz->loc, "全局数组声明期望 ']'");
        after = rb->next;
                                                      
        if (after && is_punct(after, '['))
          error_at(after->loc, "全局二维数组暂不支持（只开局部 int m[行][列]；"
                               "全局要二维请用一维 g[行*列] 自己算下标）");
      }

                                         
      if (after && is_punct(after, '(')) break;

                                            
      if (!(after && (is_punct(after, ';') || is_punct(after, '=') || is_punct(after, ','))))
        break;                          

                                           
      if (find_global(prog, name) >= 0)
        error_at(name->loc, "全局变量 '%.*s' 重复声明", name->len, name->loc);
      for (int i = 0; i < prog->nfuncs; i++)
        if ((int)strlen(prog->funcs[i].name) == name->len
            && strncmp(prog->funcs[i].name, name->loc, name->len) == 0)
          error_at(name->loc, "全局变量 '%.*s' 与同名函数冲突（读变量和调函数会分不清）",
                   name->len, name->loc);

                                                                                  
                                                                     
                                                      
                                                                              
                                                                        
                                                       
      if (is_ptr && arr_len > 0)
        error_at(name->loc, "指针全局不支持数组形式（`int *g[4]` 是「4 个指针」——数组元素是指针的全局还没开）");

                                                    
                                                                          
                                                                          
      int elem_ty = base_ty;
      int ty = (arr_len > 0) ? TY_ARR : base_ty;
      int count = (arr_len > 0) ? arr_len : 1;
      int esize;
      int align;
      if (is_struct_ty) {
        StructDef *sd = &prog->structs[struct_sid];
        if (is_ptr) {
                                                                           
          ty = TY_PTR; elem_ty = TY_INT; count = 1; esize = 8; align = 8;
        } else if (arr_len > 0) {
                                                                     
          ty = TY_ARR; elem_ty = TY_STRUCT; count = arr_len;
          esize = 8 * ((sd->size + 7) / 8);
          align = sd->align > 0 ? sd->align : 1;
        } else {
                                                                  
          ty = TY_STRUCT; elem_ty = TY_INT; count = 1;
          esize = sd->size;
          align = sd->align > 0 ? sd->align : 1;
        }
      } else {
        if (is_ptr) { ty = TY_PTR; count = 1; }                                                        

                                                                       
                                                                        
                                                                        
                                                       
        esize = ty_is64(base_ty) ? ty_arr_stride(TY_INT64)                                 
              : ty_is8(base_ty) ? 1                                                         
              : (base_ty == TY_DOUBLE) ? 8
              : (arr_len > 0) ? ty_arr_stride(base_ty) : 8;                                                          
        if (is_ptr) esize = 8;                                                        
        align = (esize > 8) ? 8 : esize;
      }

      long long total = (long long)esize * count;
                                                                              
      if (total > (long long)FLINT_MAX_DATA)
        error_at(name->loc, "全局变量过大（%lld 字节）——.data 单节上限 %d 字节",
                 total, FLINT_MAX_DATA);

           
      if (prog->nglobals == prog->globals_cap) {
        prog->globals_cap = prog->globals_cap ? prog->globals_cap * 2 : 8;
        prog->globals = realloc(prog->globals,
                                (size_t)prog->globals_cap * sizeof(GlobalVar));
        if (!prog->globals) error("内存不足（全局变量表）");
      }
      GlobalVar *g = &prog->globals[prog->nglobals];
      memset(g, 0, sizeof(GlobalVar));
      g->name = qual_name(name);
      g->len = (int)strlen(g->name);
      g->ty = ty;
      g->elem_ty = elem_ty;
      g->arr_len = count;
      g->struct_idx = is_struct_ty ? struct_sid : -1;                                            
      g->fn_sig = FN_SIG_NONE;                                                          
      g->size = (int)total;
      g->doff = align_up(cur, align);
      g->init_len = 0;
      cur = g->doff + g->size;
      if (cur > FLINT_MAX_DATA)
        error_at(name->loc, "全局变量总量超出 .data 单节上限（%d 字节）——第一版不开放多节 .data",
                 FLINT_MAX_DATA);

                                         
      if (is_punct(after, '=')) {
        if (is_struct_ty) {
                                                                              
                                                           
                                                               
                                                                 
                                                          
          if (is_ptr)
            error_at(after->loc, "struct 指针全局暂不支持初值——请在函数里赋值（例如 gp = &g; 或 gp = 0;）");
          else
            error_at(after->loc, "struct 全局变量暂不支持整体初始化（`struct E g = {...}`）——全局 struct 只有 .bss 语义（全零）；要初值请在 main 里逐字段赋值，或用局部 struct 造好后整体拷贝 g = 局部值");
          while (after->kind != TK_EOF && !is_punct(after, ',') && !is_punct(after, ';'))
            after = after->next;
        } else if (is_ptr) {
          error_at(after->loc, "指针全局暂不支持初值——请在函数里赋值（例如 g = 0; 或 g = new ...），"
                               "避免把 4 字节常量写进 8 字节指针槽");
        } else {
          Token *vt = after->next;
          int ilen = 0;
          const uint8_t *bytes = parse_global_init(vt, base_ty, count, esize, &ilen);
                                                                                
                                                                         
                                                             
                                                                         
                                                      
          if (ilen > FLINT_MAX_DATA)
            error_at(name->loc, "全局变量初值过长（%d 字节，上限 %d）", ilen, FLINT_MAX_DATA);
          if (ilen > 0) {
            g->init = malloc((size_t)ilen);
            if (!g->init) error("内存不足（全局变量初值）");
            memcpy(g->init, bytes, (size_t)ilen);
          }
          g->init_len = ilen;
          free((void *)bytes);
                                            
                                                                    
                                                                         
                                                                          
                                                                     
                                                      
                                                            
          {
            int brace = 0;
            while (after->kind != TK_EOF) {
              if (is_punct(after, '{')) brace++;
              else if (is_punct(after, '}')) brace--;
              else if (brace <= 0 && (is_punct(after, ',') || is_punct(after, ';'))) break;
              after = after->next;
            }
          }
        }
      }
      prog->nglobals++;

                                                      
      if (is_punct(after, ',')) { t = after->next; continue; }
      t = after;                 
      break;
    }
  }

                                                       
  prog->data_size = cur > 0 ? ((cur + 0xFFF) / 0x1000) * 0x1000 : 0;
}

                                        
                         
//@fn 1 c6624da8bc763580e69ac8c5a6ecb4cc99456f89e818708c5c345e497c5310e2 #01559
static void collect_funcs(Token *tok, Program *prog) {  int n = 0, cap = 8;
  prog->funcs = calloc((size_t)cap, sizeof(FuncDef));
  prog->main_index = -1;

  for (Token *t = tok; t->kind != TK_EOF; t = t->next) {
                                             
    if (is_ident(t, "api")) {
      while (t->kind != TK_EOF && !is_punct(t, ';')) t = t->next;
      continue;
    }
                                                                                            
    bool is_ret = is_ident(t, "void") || is_ident(t, "struct") || type_kw_of(t) >= 0;
    if (!is_ret) continue;
    Token *name = t->next;
                                                            
                                                                           
                                                                             
                                                            
                                                               
    bool ret_is_ptr = false;
    int pre_ret_ty = TY_INT;
    int pre_struct = -1;                                           
    if (is_ident(t, "void")) pre_ret_ty = TY_INT;                                                   
    else if (type_kw_of(t) >= 0) pre_ret_ty = type_kw_of(t);                  
    else if (is_ident(t, "struct")) {
      if (!name || name->kind != TK_IDENT || is_keyword(name)) continue;               
                                                                      
                                                                   
                                                                   
      if (!is_punct(name->next, '*')) {
        pre_struct = find_struct(prog, name);
        if (pre_struct < 0) continue;                                 
      }
      name = name->next;
    }
    if (name && is_punct(name, '*')) { name = name->next; ret_is_ptr = true; }                         
    if (!name || name->kind != TK_IDENT) continue;
    Token *lp = name->next;
    if (!lp || !is_punct(lp, '(')) continue;

           
    char *qnm = qual_name(name);
    for (int i = 0; i < n; i++) {
      FuncDef *f = &prog->funcs[i];
      if (strcmp(f->name, qnm) == 0)
        error_at(name->loc, "函数 '%.*s' 重复定义", name->len, name->loc);
    }
    free(qnm);
    if (n == cap) {
      cap *= 2;
      prog->funcs = realloc(prog->funcs, (size_t)cap * sizeof(FuncDef));
    }
    FuncDef *f = &prog->funcs[n];
    memset(f, 0, sizeof(FuncDef));
    f->name = qual_name(name);
    f->is_main = is_ident(name, "main");
                                                                 
                                                                        
    f->ret_ty = ret_is_ptr ? TY_PTR : (pre_struct >= 0 ? TY_STRUCT : pre_ret_ty);
                                                           
                                                                       
    f->ret_elem = ret_is_ptr ? pre_ret_ty : TY_INT;
    f->ret_struct = ret_is_ptr ? -1 : pre_struct;
                                                                      
                                                                          
                                                                          
                                                               
    {
      Token *pt = lp->next;
      int pi = 0;
      for (int z = 0; z < FUNC_MAX_ARGS; z++) f->param_sig[z] = FN_SIG_NONE;                             
      while (pt && pt->kind != TK_EOF && !is_punct(pt, ')') && pi < FUNC_MAX_ARGS) {
                                                                   
                                                              
                                                                 
        {
          Token *q = pt;
          int pr_ty = TY_INT, pr_elem = TY_INT;
          bool pr_void = false, fp = false;
          if (is_ident(q, "void") && is_punct(q->next, '(')) { pr_void = true; fp = true; q = q->next; }
          else if (is_ident(q, "int") || is_ident(q, "char") || is_ident(q, "double")) {
            if (is_ident(q, "char")) { pr_ty = TY_CHAR; pr_elem = TY_CHAR; }
            else if (is_ident(q, "double")) { pr_ty = TY_DOUBLE; pr_elem = TY_DOUBLE; }
            q = q->next;
            if (is_punct(q, '*') && is_punct(q->next, '(')) { pr_ty = TY_PTR; q = q->next; }
            if (is_punct(q, '(')) fp = true;
          }
          if (fp) {
            FuncSig ps;
            Token *pn = NULL;
            int psz = 0;
            pt = parse_funcptr_decl(&ps, q, pr_ty, pr_elem, -1, pr_void, &pn, &psz);
                                                         
                                                                      
            if (psz > 0)
              error_at(pn->loc, "函数指针数组作函数形参暂不支持（v2.6.0 边界）——"
                                "请传单个函数指针，或在函数内声明数组后逐个赋值");
            f->param_ty[pi] = TY_FUNCPTR;
            f->param_ref[pi] = false;
            f->param_sig[pi] = add_sig_prog(prog, ps);
            pi++;
            if (pt && is_punct(pt, ',')) { pt = pt->next; continue; }
            break;
          }
        }
        bool pdbl = false;
        bool pi64p = false;                                               
        int puns = -1;                                                 
        if (is_ident(pt, "double")) { pdbl = true; pt = pt->next; }
        else if (type_kw_of(pt) >= 0) {
          int pt0 = type_kw_of(pt);
          pi64p = ty_is64(pt0);
          if (ty_uns(pt0)) puns = pt0;
          pt = pt->next;
        }
        else if (is_ident(pt, "struct")) { pt = pt->next; if (pt) pt = pt->next; }                   
                                                                              
                                                        
                                                         
        bool pdir = false;
        bool pref = false;                                            
        while (pt && (is_punct(pt, '&') || is_punct(pt, '*'))) {
          if (is_punct(pt, '*')) pdir = true;
          if (is_punct(pt, '&')) pref = true;
          pt = pt->next;
        }
        if (pt && pt->kind == TK_IDENT) pt = pt->next;                                     
                                                              
                                                                             
                                                          
                                                                
                                                              
                                                                 
                                                                           
                                                                  
                                                                  
        f->param_ty[pi] = (pdbl && !pdir) ? TY_DOUBLE
                        : (puns >= 0 && !pdir) ? puns                              
                        : (pi64p && !pdir) ? TY_INT64
                        : (pdir ? TY_PTR : TY_INT);
                                                         
                                                                        
        f->param_ref[pi] = pref;
        pi++;
        if (pt && is_punct(pt, ',')) { pt = pt->next; continue; }
        break;
      }
                                                               
                                                                    
                                                                                          
                                                             
      f->nargs = pi;
    }
    if (f->is_main) {
      if (prog->main_index >= 0)
        error_at(name->loc, "main 函数重复定义");
      prog->main_index = n;
    }
    n++;
  }
  prog->nfuncs = n;
}

                                             
                                                                          
                                                              
                                                                      
                                                                             
                                                  
                                                          
  
                                              
                  
                                                                
                                                                          
                                                                                  
                                     
                                                                
                                   
//@fn 1 b29c9a109f51080abc34afcd611cefc6b2b17f6b5f31f0ba8d07fbc666947786 #01560
static bool api_param_same_class(int a, int b) {
  if (a == b) return true;
  return a != TY_DOUBLE && b != TY_DOUBLE && !ty_is64(a) && !ty_is64(b);
}
//@fn 1 96724a4b36e57ee06f791a03f173bf089e6f27af652c33a95e7ea58435ed00b9 #01561
static void collect_apis(Token *tok, Program *prog) {
  prog->apis = NULL; prog->napis = 0; prog->apis_cap = 0;
  while (tok->kind != TK_EOF && is_ident(tok, "api")) {
    Token *decl_start = tok;
    tok = tok->next;
    char *dll = NULL;
    if (tok->kind == TK_IDENT) {
      dll = malloc((size_t)tok->len + 1);
      memcpy(dll, tok->loc, (size_t)tok->len);
      dll[tok->len] = '\0';
    } else if (tok->kind == TK_STR) {
      dll = malloc((size_t)tok->slen + 1);
      memcpy(dll, tok->sval, (size_t)tok->slen);
      dll[tok->slen] = '\0';
      if (dll[0] == '\0')
        error_at(tok->loc, "api 的模块名字符串不能为空");
    } else {
      error_at(tok->loc, "api 后需跟模块名（裸短名如 user32，或字符串字面量如 \"cabridge.dll\"）");
    }
                                                    
                                                                          
                                                                    
                                                                          
                                          
    {
      int modlen = pe_import_module_name_len(dll);
      if (modlen > IMPORT_DLL_NAME_MAX)
        error_at(tok->loc,
                 "导入模块名过长：写出名最长 63 字节，现在 %d 字节（%s）——"
                 "名字会被截断成半个路径、进程启动期才报错，请缩短模块名",
                 modlen,
                 (strchr(dll, '.') || strchr(dll, '\\') || strchr(dll, '/'))
                   ? "含 '.' / '/' / '\\' 故原样写，不补后缀"
                   : "裸短名会自动补 \".dll\" 后缀，含后缀一起算");
    }
    tok = tok->next;

    bool ret_void = false;
    int ret_ty = TY_INT;                                                                    
                                                                                         
    int param_ty[API_MAX_ARGS];                                                                  
    for (int i = 0; i < API_MAX_ARGS; i++) param_ty[i] = TY_INT;
    if (is_ident(tok, "void")) ret_void = true;
    else if (is_ident(tok, "ptr")) ret_ty = TY_PTR;
    else if (is_ident(tok, "double")) { ret_ty = TY_DOUBLE; ret_void = false; }                       
                                                                  
    else if (is_ident(tok, "int_64")) { ret_ty = TY_INT64; ret_void = false; }
    else if (is_ident(tok, "uint_64")) { ret_ty = TY_UINT64; ret_void = false; }
    else if (!is_ident(tok, "int"))
      error_at(tok->loc, "api 返回类型须为 int / int_64 / uint_64 / void / ptr / double（ptr = 64 位句柄/指针；"
                          "int_64/uint_64 = 64 位整数，值走 rax 全 64 位）");
    tok = tok->next;

    if (tok->kind != TK_IDENT)
      error_at(tok->loc, "api 声明期望函数名");
    char *name = malloc((size_t)tok->len + 1);
    memcpy(name, tok->loc, (size_t)tok->len);
    name[tok->len] = '\0';
    tok = tok->next;

                         
    for (int i = 0; i < prog->nfuncs; i++)
      if (strcmp(prog->funcs[i].name, name) == 0)
        error_at(tok->loc, "API '%.*s' 与本地函数重名", (int)strlen(name), name);
                                                  

    if (!is_punct(tok, '(')) error_at(tok->loc, "api 声明期望 '('");
    tok = tok->next;
    int nargs = 0;
    if (!is_punct(tok, ')')) {
      for (;;) {
        if (nargs >= API_MAX_ARGS)
          error_at(tok->loc, "API 参数最多 %d 个（4 寄存器 + %d 栈参，v1.4.0 由 12 提到 16：CreateFontA 14 参）",
                   API_MAX_ARGS, API_MAX_ARGS - 4);
                                                                                  
        if (is_ident(tok, "double")) param_ty[nargs] = TY_DOUBLE;
        else if (is_ident(tok, "ptr")) param_ty[nargs] = TY_PTR;
        else if (is_ident(tok, "int_64")) param_ty[nargs] = TY_INT64;
        else if (is_ident(tok, "uint_64")) param_ty[nargs] = TY_UINT64;
        else if (!is_ident(tok, "int"))
          error_at(tok->loc, "api 参数类型只能是 int / int_64 / uint_64 / double / ptr（ptr = 64 位句柄/指针，"
                              "double = XMM 通道；int_64/uint_64 = 64 位整数，值走 GP 全 64 位）");
        tok = tok->next;
        nargs++;
        if (!is_punct(tok, ',')) break;
        tok = tok->next;
      }
    }
    if (!is_punct(tok, ')')) error_at(tok->loc, "api 声明期望 ')'");
    tok = tok->next;
                                                    
                                                                        
    char *import_name = NULL;
    if (is_ident(tok, "as")) {
      tok = tok->next;
      if (tok->kind != TK_STR) error_at(tok->loc, "as 后需跟 DLL 里的真实函数名字符串（as \"_printf\"）");
      import_name = malloc((size_t)tok->slen + 1);
      memcpy(import_name, tok->sval, (size_t)tok->slen);
      import_name[tok->slen] = '\0';
      tok = tok->next;
    }
    if (!is_punct(tok, ';')) error_at(tok->loc, "api 声明期望 ';'");
    tok = tok->next;

                                                          
                                                   
    bool api_dup_ok = false;
    for (int i = 0; i < prog->napis; i++)
      if (strcmp(prog->apis[i].name, name) == 0) {
        ApiDef *ex = &prog->apis[i];
                                                                              
                                                                          
        bool same = (ex->nargs == nargs && ex->ret_void == ret_void && ex->ret_ty == ret_ty);
        for (int k = 0; same && k < nargs && k < API_MAX_ARGS; k++)
          if (!api_param_same_class(ex->param_ty[k], param_ty[k])) same = false;
        if (same) {
          api_dup_ok = true;          
          break;
        }
        error_at(tok->loc, "API '%.*s' 重复声明但签名不一致（已声明 %d 参 %s）",
                 (int)strlen(name), name, ex->nargs, ex->dll);
      }
    if (api_dup_ok) continue;                      

    if (prog->napis == prog->apis_cap) {
      int cap = prog->apis_cap ? prog->apis_cap * 2 : 8;
      prog->apis = realloc(prog->apis, (size_t)cap * sizeof(ApiDef));
      prog->apis_cap = cap;
    }
    ApiDef *a = &prog->apis[prog->napis++];
    memset(a, 0, sizeof(ApiDef));
    a->dll = dll;
    a->name = name;
    a->nargs = nargs;
    a->ret_void = ret_void;
    a->ret_ty = ret_ty;            
    a->import_name = import_name;                             
    for (int i = 0; i < nargs && i < API_MAX_ARGS; i++) a->param_ty[i] = param_ty[i];             
    (void)decl_start;
  }
}

                                     
//@fn 1 15576b8b60b56ba8a045fb6f5f5f205009e042e521c31e43b49bf86543a96bf7 #01562
static int find_api(Program *prog, Token *tok) {
  for (int i = 0; i < prog->napis; i++) {
    ApiDef *a = &prog->apis[i];
    if ((int)strlen(a->name) == tok->len && strncmp(a->name, tok->loc, tok->len) == 0)
      return i;
  }
  return -1;
}

                                     
//@fn 1 b00e39129a86a9d357bfc1bb2ac52c082f266b18a3dd2dac2358a9da8818d8d2 #01563
static int ensure_api(Program *prog, const char *dll, const char *name, int nargs, bool ret_void) {
  for (int i = 0; i < prog->napis; i++)
    if (strcmp(prog->apis[i].name, name) == 0)
      return i;
  if (prog->napis == prog->apis_cap) {
    int cap = prog->apis_cap ? prog->apis_cap * 2 : 8;
    prog->apis = realloc(prog->apis, (size_t)cap * sizeof(ApiDef));
    prog->apis_cap = cap;
  }
  ApiDef *a = &prog->apis[prog->napis++];
  memset(a, 0, sizeof(ApiDef));
  a->dll = strdup(dll);
  a->name = strdup(name);
  a->nargs = nargs;
  a->ret_void = ret_void;
  return prog->napis - 1;
}

                                                                
                                               
                                                        
                                                 
                                        
                                                            
                                                      
                                               
                                           
                                                     
                                   
//@fn 1 0eed0b262f00f833408a4b2aff04a2475c32a16caba98918eedf73b2dd6107d4 #01564
static void strict_read(Parser *p, Node *n) {
  if (!flint_strict || !n || n->kind != ND_VAR) return;
  if (n->is_global || n->is_ref) return;
  LVar *v = lv_by_offset(p->all_lvars, n->offset);
  if (!v) return;                                                           
  if (v->ty == TY_ARR || v->ty == TY_STRUCT) return;           
  if (v->may_inited) return;
  if (n->loc)
    error_at(n->loc, "[E-STRICT-UNINIT] 局部量 '%s' 在这里被读取，但从声明到现在从没赋过值"
                     "（读到的是栈上残留）——请声明时给初值（int %s = 0;）或先赋值", v->name, v->name);
  error("[E-STRICT-UNINIT] 局部量 '%s' 在这里被读取，但从声明到现在从没赋过值（读到的是栈上残留）"
        "——请声明时给初值（int %s = 0;）或先赋值", v->name, v->name);
}

//@fn 1 67e171b574ba31a73e66725e7b5ebef2ed52e9f0ad228223cbd1e17a5c00586c #01565
static void strict_mark(Parser *p, Node *n) {
  if (!n || n->kind != ND_VAR) return;
  LVar *v = lv_by_offset(p->all_lvars, n->offset);
  if (v) v->may_inited = true;
}

//@fn 1 7959e1eac66cc90f5bf998b847af23d8ee67fc1662fb539324bea33740e62dd2 #01566
static void strict_walk(Parser *p, Node *n) {
  if (!n) return;
  switch (n->kind) {
    case ND_ASSIGN:
      strict_walk(p, n->rhs);
      if (n->lhs && n->lhs->kind == ND_VAR) strict_mark(p, n->lhs);
      else strict_walk(p, n->lhs);                                               
      return;
    case ND_ADD_ASSIGN: case ND_SUB_ASSIGN: case ND_MUL_ASSIGN:
    case ND_DIV_ASSIGN: case ND_MOD_ASSIGN:
    case ND_AND_ASSIGN: case ND_OR_ASSIGN: case ND_XOR_ASSIGN:
    case ND_SHL_ASSIGN: case ND_SHR_ASSIGN:
    case ND_PRE_INC: case ND_PRE_DEC: case ND_POST_INC: case ND_POST_DEC:
      strict_read(p, n->lhs);                          
      strict_walk(p, n->rhs);
      if (n->lhs && n->lhs->kind == ND_VAR) strict_mark(p, n->lhs);
      else strict_walk(p, n->lhs);
      return;
    case ND_ADDR:                                                         
      strict_mark(p, n->lhs);
      return;
    case ND_REF_BIND:                                          
      strict_mark(p, n->rhs);
      strict_mark(p, n->lhs);
      return;
    case ND_SHARED_ACQUIRE:                                                                
      strict_walk(p, n->rhs);
      strict_mark(p, n->lhs);
      return;
                                      
                                                                                 
                                                                           
                                           
    case ND_IF:
      strict_walk(p, n->lhs);
      strict_walk(p, n->rhs);
      strict_walk(p, n->els);
      strict_walk(p, n->next);
      return;
    case ND_WHILE:
      strict_walk(p, n->lhs);
      strict_walk(p, n->rhs);
      strict_walk(p, n->next);
      return;
    case ND_FOR:
      strict_walk(p, n->init);
      strict_walk(p, n->cond);
      strict_walk(p, n->rhs);
      strict_walk(p, n->inc);
      strict_walk(p, n->next);
      return;
    case ND_VAR:
      strict_read(p, n);
      return;
    default: break;
  }
  strict_walk(p, n->lhs);
  strict_walk(p, n->rhs);
  strict_walk(p, n->els);
  strict_walk(p, n->init);
  strict_walk(p, n->cond);
  strict_walk(p, n->inc);
  strict_walk(p, n->next);
}

                                                   
//@fn 1 696ec6cfd8e90cf6708762fb6fd4df661e0288188470f9f67ed8a3c738ba09ac #01567
static void strict_uninit_func(Parser *p, Node *body) {
  for (Node *s = body; s; s = s->next) strict_walk(p, s);
}

                                         
                                     
                                                         
                                                                                         
                                                 
                                                             
  
                                                                 
                                                          
  
                                                                          
                                                           
                                                 
                               
static Node *opt_chain(Node *chain, bool in_switch);

                                                     
//@fn 1 5f61faeb78fa833992592e7204184d9639bb5a8e40cb2b720fcfb99aff5c10ed #01568
static Node *opt_stmt(Node *s) {
  if (!s) return NULL;
  switch (s->kind) {
    case ND_BLOCK:
      s->rhs = opt_chain(s->rhs, false);
      return s;
    case ND_IF:
      s->rhs = opt_stmt(s->rhs);                                         
      s->els = opt_stmt(s->els);
      if (s->lhs && s->lhs->kind == ND_NUM)               
        return s->lhs->val ? s->rhs : s->els;                   
      return s;
    case ND_WHILE:
      s->rhs = opt_stmt(s->rhs);
      if (s->lhs && s->lhs->kind == ND_NUM && s->lhs->val == 0) return NULL;                   
      return s;
    case ND_FOR:
      s->rhs = opt_stmt(s->rhs);
      if (s->cond && s->cond->kind == ND_NUM && s->cond->val == 0) {
        if (!s->init) return NULL;                                           
        if (!s->init->next) return s->init;                            
        Node *b = new_node(ND_BLOCK, NULL, NULL);                            
        b->rhs = s->init;
        return b;
      }
      return s;
    case ND_SWITCH:
      s->rhs = opt_chain(s->rhs, true);                                   
      return s;
    default:
      return s;
  }
}

//@fn 1 f33b25bcd74d077c17e43b644369d04cb49ad20b26619ec35db48592d432c64c #01569
static bool opt_is_terminator(Node *s) {
  return s && (s->kind == ND_RETURN || s->kind == ND_BREAK || s->kind == ND_CONTINUE);
}
                                               
//@fn 1 bc49e745442805fb87f239fe553277e589e7e04731f262db6f7ebbf585467ab1 #01570
static bool opt_chain_terminates(Node *chain) {
  if (!chain) return false;
  Node *last = chain;
  while (last->next) last = last->next;
  if (opt_is_terminator(last)) return true;
  if (last->kind == ND_BLOCK) return opt_chain_terminates(last->rhs);
  return false;
}

//@fn 1 9c53ecaed16cef611942f48d1e1f374c2de918e9565e532b8d455d65bd75bf6f #01571
static Node *opt_chain(Node *chain, bool in_switch) {
  Node head = {0};
  Node *tail = &head;
  bool dead = false;                                       
  for (Node *s = chain; s; ) {
    Node *rest = s->next;                                 
    s->next = NULL;
    if (!dead) {
      Node *r = opt_stmt(s);
      if (r) {
        tail->next = r;
        while (tail->next) tail = tail->next;
        if (!in_switch && opt_chain_terminates(r)) dead = true;
      }
    }
    s = rest;
  }
  return head.next;
}


                            
                                          
                                                               
                                                   
static Token *g_recover_body_open = NULL;

//@fn 1 f96373f91f3524a32b296016724a51e2685f64a47d3bfea67b075c1227e08f65 #01572
static void parse_funcdef(Parser *p, Program *prog, int fi) {
  FuncDef *fn = &prog->funcs[fi];

                                        
                                                                     
                                                
                                                                  
                                                            
                                     
                                                  
  {
                                                        
    Token *nt = p->tok->next;
    if (nt && is_punct(nt, '*')) nt = nt->next;
    if (nt && nt->kind == TK_IDENT && find_global(prog, nt) >= 0)
      error_at(nt->loc, "函数 '%.*s' 与同名全局变量冲突（读变量和调函数会分不清）",
               nt->len, nt->loc);
  }

                                                                                 
                                 
  bool is_void_ret = false;
  int ret_ty = TY_INT;
  int ret_sidx = -1;
  if (is_ident(p->tok, "void")) {
    is_void_ret = true;
    p->tok = p->tok->next;
  } else if (is_ident(p->tok, "struct")) {
    p->tok = p->tok->next;
    if (p->tok->kind != TK_IDENT || is_keyword(p->tok))
      error_at(p->tok->loc, "struct 后需跟类型名");
    ret_sidx = find_struct(p->prog, p->tok);
    if (ret_sidx < 0)
      error_at(p->tok->loc, "未定义的结构体类型 '%.*s'", p->tok->len, p->tok->loc);
    p->tok = p->tok->next;
    ret_ty = TY_STRUCT;
  } else if (is_ident(p->tok, "char")) {
    ret_ty = TY_CHAR;
    p->tok = p->tok->next;
  } else if (type_kw_of(p->tok) >= 0) {
                                                                          
    ret_ty = type_kw_of(p->tok);
    p->tok = p->tok->next;
  } else if (is_ident(p->tok, "double")) {                                        
    ret_ty = TY_DOUBLE;
    p->tok = p->tok->next;
  } else if (is_ident(p->tok, "int")) {
    p->tok = p->tok->next;
  } else {
    error_at(p->tok->loc, "函数返回类型须为 int / int_64 / char / double / uint_8 / uint_32 / uint_64 / void / struct 名（指针返回加 *）");
  }

  if (is_void_ret) {
    if (consume(p, '*'))
      error_at(p->tok->loc, "void 不能返回指针");
    if (fn->is_main)
      error_at(p->tok->loc, "main 必须返回 int（退出码 = main 返回值）");
    fn->ret_void = true;
  } else {
                                                                
                                                                
                                                                    
    bool struct_val_ret = (ret_ty == TY_STRUCT && !is_punct(p->tok, '*'));
    if (consume(p, '*')) {                                               
                                                                              
      if (fn->is_main)
        error_at(p->tok->loc, "main 必须返回 int（退出码 = main 返回值）");
                                                                           
      fn->ret_elem = (ty_isint(ret_ty) || ret_ty == TY_DOUBLE) ? ret_ty : TY_INT;
      fn->ret_struct = (ret_ty == TY_STRUCT) ? ret_sidx : -1;
      fn->ret_ty = TY_PTR;
    } else if (struct_val_ret) {
      if (fn->is_main)
        error_at(p->tok->loc, "main 必须返回 int（退出码 = main 返回值）");
      fn->ret_ty = TY_STRUCT;
      fn->ret_elem = TY_INT;
      fn->ret_struct = ret_sidx;
      fn->retbuf_off = 0;                            
    } else {
      if (fn->is_main && ret_ty != TY_INT)
        error_at(p->tok->loc, "main 必须返回 int（退出码 = main 返回值）");
      fn->ret_ty = (ty_isint(ret_ty) || ret_ty == TY_DOUBLE) ? ret_ty : TY_INT;                     
    }
  }
  Token *name = p->tok;
  if (name->kind != TK_IDENT) error_at(name->loc, "期望函数名");
  p->tok = p->tok->next;

  skip(p, '(');

                                         
  p->var_count = 0;
  p->next_offset = 8;
  p->all_lvars = NULL;                                     
                                                     
                                                               
                                                 
  p->fn_ret_struct = (fn->ret_ty == TY_STRUCT) ? fn->ret_struct : -1;                                
  p->fn_retbuf_off = 0;
  if (p->fn_ret_struct >= 0) {
    fn->retbuf_off = p->next_offset;
    p->next_offset += 8;
    p->var_count += 1;
    p->fn_retbuf_off = fn->retbuf_off;
  }
  fn->nargs = 0;                                          
  for (int z = 0; z < FUNC_MAX_ARGS; z++) fn->param_sig[z] = FN_SIG_NONE;                             
  scope_push(p);
  p->fn_ret_void = fn->ret_void;
  p->fn_ret_dbl = (!fn->ret_void && fn->ret_ty == TY_DOUBLE);                                    
  p->fn_ret_ty = fn->ret_void ? TY_INT : fn->ret_ty;                                             

  if (fn->is_main && !is_punct(p->tok, ')'))
    error_at(p->tok->loc, "main 函数不需要参数");
  if (!is_punct(p->tok, ')')) {
    for (;;) {
                                                                       
      int ty = TY_INT;
      int elem = TY_INT;                                                                
      int sidx = -1;
      bool is_struct = false;
      bool pchar = false;                         
      bool pi64 = false;                                    
                                                                                         
                                               
                                                     
      {
        Token *t0 = p->tok;
        int pr_ty = TY_INT, pr_elem = TY_INT;
        bool pr_void = false, is_fp = false;
        if (is_ident(t0, "void") && is_punct(t0->next, '(')) {
          pr_void = true; is_fp = true; t0 = t0->next;
        } else if (is_ident(t0, "int") || is_ident(t0, "char") || is_ident(t0, "double")) {
          if (is_ident(t0, "char")) { pr_ty = TY_CHAR; pr_elem = TY_CHAR; }
          else if (is_ident(t0, "double")) { pr_ty = TY_DOUBLE; pr_elem = TY_DOUBLE; }
          t0 = t0->next;
          if (is_punct(t0, '*') && is_punct(t0->next, '(')) { pr_ty = TY_PTR; t0 = t0->next; }
          if (is_punct(t0, '(')) is_fp = true;
        }
        if (is_fp) {
          FuncSig ps;
          Token *pn = NULL;
          int psz = 0;
          p->tok = parse_funcptr_decl(&ps, t0, pr_ty, pr_elem, -1, pr_void, &pn, &psz);
                                                       
          if (psz > 0)
            error_at(pn->loc, "函数指针数组作函数形参暂不支持（v2.6.0 边界）——"
                              "请传单个函数指针，或在函数内声明数组后逐个赋值");
          if (fn->nargs >= FUNC_MAX_ARGS)
            error_at(pn->loc, "函数参数最多 %d 个（前 4 个走 rcx/rdx/r8/r9、第 5 个起走栈参，v1.4.26）",
                     FUNC_MAX_ARGS);
          int psig = add_sig(p, ps);
          LVar *v = new_lvar(p, pn, false, TY_FUNCPTR, 0, 0, -1, TY_INT);
          v->fn_sig = psig;
          v->is_param = true;                                   
          v->may_inited = true;                                          
          fn->param_offsets[fn->nargs] = v->offset;
          fn->param_ref[fn->nargs] = false;
          fn->param_ty[fn->nargs] = TY_FUNCPTR;                              
          fn->param_sig[fn->nargs] = psig;                    
          fn->nargs++;
          if (!consume(p, ',')) break;
          continue;
        }
      }
      if (is_ident(p->tok, "struct")) {
        p->tok = p->tok->next;
        if (p->tok->kind != TK_IDENT || is_keyword(p->tok))
          error_at(p->tok->loc, "struct 后需跟类型名");
        sidx = find_struct(p->prog, p->tok);
        if (sidx < 0)
          error_at(p->tok->loc, "未定义的结构体类型 '%.*s'", p->tok->len, p->tok->loc);
        p->tok = p->tok->next;
        ty = TY_STRUCT;
        is_struct = true;
      } else if (is_ident(p->tok, "void")) {
        error_at(p->tok->loc, "void 不能作参数类型（无参函数直接写 f()）");
      } else if (type_kw_of(p->tok) >= 0) {
                                                                    
                                                                                  
                                                                        
        int pt0 = type_kw_of(p->tok);
        p->tok = p->tok->next;
        ty = pt0;
        elem = pt0;
        pchar = ty_is8(pt0);
        pi64 = ty_is64(pt0);
      } else if (is_ident(p->tok, "double")) {
                                                                                 
                                                          
                                                                            
        p->tok = p->tok->next;              
        ty = TY_DOUBLE;
        elem = TY_DOUBLE;
      } else if (!is_ident(p->tok, "int")) {
        error_at(p->tok->loc, "参数需以 'int'/'int_64'/'char'/'double'/'struct' 开头");
      } else {
        p->tok = p->tok->next;           
      }
      bool ref = consume(p, '&');
      bool ptr = consume(p, '*');
      if (ref && ptr)
        error_at(p->tok->loc, "引用与指针不能组合（v0.7 单修饰符）");
      if (is_struct && !ref && !ptr)
        error_at(p->tok->loc, "结构体按值传参暂不支持，用指针/引用（struct S *p 或 struct S &r）");
      if (ref && pchar)
        error_at(p->tok->loc, "%s 引用形参暂不支持（v1.0.5：用 %s* 指针）", ty_name(elem), ty_name(elem));
                                                                     
      if (ref && pi64)
        error_at(p->tok->loc, "%s 引用形参暂不支持（引用读是 32 位解引用，会静默截断）——"
                              "请用 %s *p 显式指针", ty_name(elem), ty_name(elem));
                                                                              
                                                                      
                                                             
      if (is_punct(p->tok, '['))
        error_at(p->tok->loc, "数组形参暂不支持，请用指针（int *p / char *p / double *p）");
      if (ptr) ty = TY_PTR;
      Token *an = p->tok;
      if (an->kind != TK_IDENT || is_keyword(an))
        error_at(an->loc, "参数需为变量名");
      if (fn->nargs >= FUNC_MAX_ARGS)
        error_at(an->loc, "函数参数最多 %d 个（前 4 个走 rcx/rdx/r8/r9、第 5 个起走栈参，v1.4.26）",
                 FUNC_MAX_ARGS);
      LVar *v = new_lvar(p, an, ref, ty, 0, 0, sidx, elem);                               
      v->is_param = true;                                   
      v->may_inited = true;                                          
      fn->param_offsets[fn->nargs] = v->offset;
      fn->param_ref[fn->nargs] = ref;                              
                                  
                                                                           
                                                                
                                                           
      fn->param_ty[fn->nargs] = (ref && ty == TY_DOUBLE) ? TY_PTR : ty;
      fn->nargs++;
      p->tok = p->tok->next;
      if (!consume(p, ',')) break;
    }
  }
  skip(p, ')');
                                                             
                                                                                    
  if (p->fn_ret_struct >= 0 && fn->nargs >= FUNC_MAX_ARGS)
    error_at(p->tok->loc, "struct 按值返回的函数最多 %d 个用户参数（第 1 个整型参数 rcx 被隐藏的"
                          "返回缓冲指针占用；其余函数仍是 %d 个）",
             FUNC_MAX_ARGS - 1, FUNC_MAX_ARGS);
                                                                      
                                                           
  g_recover_body_open = p->tok;
  skip(p, '{');

  Node head = {0};
  Node *cur = &head;
  while (!is_punct(p->tok, '}')) {
    if (p->tok->kind == TK_EOF) error_at(p->tok->loc, "函数缺少右花括号 '}'");
    cur = cur->next = stmt(p);
  }
  skip(p, '}');
  scope_pop(p);

  fn->body = head.next;
  fn->var_count = p->var_count;
                                                                 
                                                                          
  fn->frame_bytes = p->next_offset;

                                                              
                                                            
  check_sret_calls(p, fn->body);

                                                               
                                                                                             
                                                  
                                                               
                              
                                                
  fn->dbg_vars = NULL;
  fn->ndbg_vars = 0;
  if (flint_debug_info) {
    int nv = 0;
    for (LVar *v = p->all_lvars; v; v = v->all_next) nv++;
    if (nv > 0) {
      DebugVar *dv = calloc((size_t)nv, sizeof(DebugVar));
      if (!dv) { fprintf(stderr, "hlc: 内存不足\n"); exit(1); }
      int i = 0;
      for (LVar *v = p->all_lvars; v; v = v->all_next) {
        DebugVar *d = &dv[i++];
        d->name = v->name;                                             
        d->slot = -v->offset;                                             
        d->line = v->line;
        d->kind = v->is_param ? 1
                : ((v->ty == TY_ARR || v->ty == TY_STRUCT) ? 2 : 0);                                 
        ty_decl_str(d->type, sizeof(d->type), v->ty, v->elem_ty, v->elem_ptr_ty,
                    v->arr_len, v->cols, v->struct_idx, p->prog);
      }
      fn->dbg_vars = dv;
      fn->ndbg_vars = nv;
    }
  }

                                                     
                                         
  if (flint_strict) strict_uninit_func(p, fn->body);

                        
  for (Node *s = fn->body; s; s = s->next) check_stmt_void(s);

                                                                 
                                                   
  fn->body = opt_chain(fn->body, false);
}

                               
                                                                 
                                                
                                      
                                                                 
                                                              
//@fn 1 f027d933f15be997c5e9921f892906083f6f99d2b863ce590168250dbcf78c8e #01573
static bool tok_starts_toplevel(Token *t) {
  if (!t || t->kind != TK_IDENT) return false;
  return is_ident(t, "int") || is_ident(t, "int_64") || is_ident(t, "char")
      || is_ident(t, "double") || is_ident(t, "void") || is_ident(t, "struct")
      || is_ident(t, "uint_8") || is_ident(t, "uint_32") || is_ident(t, "uint_64")
      || is_ident(t, "enum") || is_ident(t, "api");
}

                                          
                                                        
//@fn 1 6a3b7e6bd19588e9bab4bc151392886bb6c17840e3f33e4833d6fc328a6d63c8 #01574
static Token *skip_past_brace_group(Token *open) {
  int depth = 0;
  Token *t = open;
  for (; t && t->kind != TK_EOF; t = t->next) {
    if (is_punct(t, '{')) depth++;
    else if (is_punct(t, '}')) {
      depth--;
      if (depth == 0) return t->next;
    }
  }
  return t;                               
}

                                               
                                                                  
                                                     
//@fn 1 454a7ed4885816aaccf92e2baa2cfc730af7de14ec148f221dd056f3ba9498e7 #01575
static Token *skip_to_next_toplevel(Token *start, Token *from) {
  if (!from) return NULL;
  int paren = 0, brace = 0, brack = 0;
  for (Token *t = start; t && t != from && t->kind != TK_EOF; t = t->next) {
    if (is_punct(t, '(')) paren++;
    else if (is_punct(t, ')')) { if (paren > 0) paren--; }
    else if (is_punct(t, '[')) brack++;
    else if (is_punct(t, ']')) { if (brack > 0) brack--; }
    else if (is_punct(t, '{')) brace++;
    else if (is_punct(t, '}')) { if (brace > 0) brace--; }
  }
  bool advanced = false;
  Token *t = from;
  while (t && t->kind != TK_EOF) {
    if (is_punct(t, '(')) paren++;
    else if (is_punct(t, ')')) { if (paren > 0) paren--; }
    else if (is_punct(t, '[')) brack++;
    else if (is_punct(t, ']')) { if (brack > 0) brack--; }
    else if (is_punct(t, '{')) brace++;
    else if (is_punct(t, '}')) { if (brace > 0) brace--; }
    if (advanced && paren == 0 && brace == 0 && brack == 0 && tok_starts_toplevel(t))
      return t;
    t = t->next;
    advanced = true;
  }
  return t;                 
}

                                                                 
                                                  
static struct {
  Parser *p;
  Program *prog;
  int fi;
  Token *start;
  Scope *scope;
  int scope_nest, loop_nest, switch_nest, depth;
  char *stmt_loc;
} g_recover_saved;

                                     
//@fn 1 f87e23a480105ad3238571394719d5328eb9d76dacc8e102e618522735c6262c #01576
static void recover_after_error(void) {
  Parser *p = g_recover_saved.p;
  Program *prog = g_recover_saved.prog;
  int fi = g_recover_saved.fi;

                                                               
                                                      
  p->scope = g_recover_saved.scope;                             
  p->scope_nest = g_recover_saved.scope_nest;
  p->loop_nest = g_recover_saved.loop_nest;
  p->switch_nest = g_recover_saved.switch_nest;
  p->depth = g_recover_saved.depth;                                         
  p->var_count = 0;
  p->next_offset = 8;
  p->all_lvars = NULL;
  p->fn_ret_struct = -1;                                   
  p->fn_retbuf_off = 0;
  g_stmt_loc = g_recover_saved.stmt_loc;                       

  if (g_recover_body_open && is_punct(g_recover_body_open, '{'))
    p->tok = skip_past_brace_group(g_recover_body_open);                          
  else
    p->tok = skip_to_next_toplevel(g_recover_saved.start, p->tok);                    

                                                          
  FuncDef *fn = &prog->funcs[fi];
  fn->body = NULL;
  fn->nargs = 0;
  fn->ret_void = false;
  fn->ret_ty = TY_INT;
  fn->ret_elem = TY_INT;
  fn->ret_struct = -1;
  fn->retbuf_off = 0;                           
  fn->var_count = 0;
  fn->frame_bytes = 0;                                  
  fn->dbg_vars = NULL;
  fn->ndbg_vars = 0;
}

                                 
                                             
//@fn 1 62214cd6f5248287da3b6d32e9eb4c0d51db44d78970f841b33b482d9c88440d #01577
static void parse_funcdef_recover(Parser *p, Program *prog, int fi) {
                                                 
                                                              
  if (fi < 0 || fi >= prog->nfuncs) {
    p->tok = skip_to_next_toplevel(p->tok, p->tok);                         
    return;
  }

  g_recover_saved.p = p;
  g_recover_saved.prog = prog;
  g_recover_saved.fi = fi;
  g_recover_saved.start = p->tok;
  g_recover_saved.scope = p->scope;
  g_recover_saved.scope_nest = p->scope_nest;
  g_recover_saved.loop_nest = p->loop_nest;
  g_recover_saved.switch_nest = p->switch_nest;
  g_recover_saved.depth = p->depth;
  g_recover_saved.stmt_loc = g_stmt_loc;

  g_recover_body_open = NULL;
  if (setjmp(g_err_jb) == 0) {
    g_err_recovering = 1;
    parse_funcdef(p, prog, fi);
    g_err_recovering = 0;
    g_recover_body_open = NULL;
    return;
  }
                                      
  g_err_recovering = 0;
  recover_after_error();
}

                                                   
                                 
                                                          
                                              
                                            
//@fn 1 c2f2317abc9bdc470d2ec8f3b03a3118da03dac57f9382a0c59f8bb4804e6efa #01578
static void parse_enumdef(Parser *p, Program *prog) {
  p->tok = p->tok->next;              
  Token *nm = p->tok;
  if (nm->kind != TK_IDENT || is_keyword(nm))
    error_at(nm->loc, "enum 后需要名字（写法：enum Name { A, B }）");
  p->tok = p->tok->next;
  skip(p, '{');
  int next_val = 0;
  int count = 0;
  while (!is_punct(p->tok, '}')) {
    Token *it = p->tok;
    if (it->kind != TK_IDENT || is_keyword(it))
      error_at(it->loc, "enum 里期望常量名，得到 '%.*s'", it->len, it->loc);
    p->tok = p->tok->next;
    int val = next_val;
    if (is_punct(p->tok, '=')) {
      p->tok = p->tok->next;
      int neg = 0;
      if (is_punct(p->tok, '-')) { neg = 1; p->tok = p->tok->next; }
      if (p->tok->kind == TK_NUM) {
        val = p->tok->val;
        p->tok = p->tok->next;
      } else {
        int ei = find_enum(prog, p->tok);
        if (ei < 0)
          error_at(p->tok->loc, "enum 常量赋值只认整数字面量或已登记的枚举常量");
        val = prog->enums[ei].value;
        p->tok = p->tok->next;
      }
      if (neg) val = 0 - val;
    }
                                                               
    if (find_enum(prog, it) >= 0)
      error_at(it->loc, "枚举常量 '%.*s' 重复声明", it->len, it->loc);
    add_enum_const(prog, it, val);
    next_val = val + 1;
    count++;
    if (is_punct(p->tok, ',')) { p->tok = p->tok->next; continue; }
    break;
  }
  skip(p, '}');
  if (is_punct(p->tok, ';')) p->tok = p->tok->next;                                                 
  if (count == 0)
    error_at(nm->loc, "enum '%.*s' 里至少要有一个常量", nm->len, nm->loc);
}

                                                                 
                                                                
                                  
//@fn 1 9c34f4585da056d28753c92df4e459b951b0ba5b5a6cf444f347186e2355652d #01579
static void check_enum_conflicts(Program *prog) {
  for (int i = 0; i < prog->nenums; i++) {
    EnumConst *e = &prog->enums[i];
    if (!e->tok) continue;
    if (find_global(prog, e->tok) >= 0)
      error_at(e->tok->loc, "枚举常量 '%.*s' 与全局变量同名", e->tok->len, e->tok->loc);
    if (find_func(prog, e->tok) >= 0)
      error_at(e->tok->loc, "枚举常量 '%.*s' 与函数同名", e->tok->len, e->tok->loc);
  }
}

//@fn 1 5decbd2a76dcb2b886945787b0b1c497553b428ff6275d50be7ccf6d104285fc #01580
Program parse(Token *tok) {
  Program prog = {0};

  collect_modules(tok);

                                                             
                                                   
  preparse_enums(tok, &prog);
                                                                               
                                           
                                               
  preparse_structs(tok, &prog);
                                                        
                                                             
  collect_globals(tok, &prog);
                                        
  collect_funcs(tok, &prog);
  collect_apis(tok, &prog);
                                                
  check_enum_conflicts(&prog);
                                                                      
  prog.api_alloc = -1;
  prog.api_free = -1;
  bool need_heap = false;
  for (Token *t = tok; t->kind != TK_EOF; t = t->next)
    if (is_ident(t, "new")) { need_heap = true; break; }
  if (need_heap) {
    prog.api_alloc = ensure_api(&prog, "kernel32", "VirtualAlloc", 4, false);
    prog.api_free = ensure_api(&prog, "kernel32", "VirtualFree", 3, false);
  }
  if (prog.main_index < 0)
    error_at(tok->loc, "缺少 main 函数（程序入口）");

                             
                                                           
                                                                                               
                                                
                                                                                         
                                                    
  Parser p = { tok, NULL, 0, 8, NULL, &prog, false, 0, 0, 0, false, 0, 0, -1, 0 };
  int fi = 0;
  bool seen_toplevel = false;                                 
  while (p.tok->kind != TK_EOF) {
    if (is_ident(p.tok, "module") && p.tok->next && p.tok->next->kind == TK_IDENT
        && is_punct(p.tok->next->next, ';')) {
      p.tok = p.tok->next->next->next;
      continue;
    }
    if (is_ident(p.tok, "api")) {
      if (seen_toplevel)
        error_at(p.tok->loc, "api 声明必须放在文件最顶部（任何 struct/函数之前）");
                                       
      while (p.tok->kind != TK_EOF && !is_punct(p.tok, ';')) p.tok = p.tok->next;
      p.tok = p.tok->next;
      continue;
    }
    if (is_ident(p.tok, "enum")) {
      seen_toplevel = true;
                                                                 
                                                                  
      Token *en = p.tok->next;
      if (en && en->kind == TK_IDENT && !is_keyword(en) && is_punct(en->next, '{')) {
        while (p.tok->kind != TK_EOF && !is_punct(p.tok, '}')) p.tok = p.tok->next;
        if (p.tok->kind == TK_EOF) error_at(p.tok->loc, "enum 缺少右花括号 '}'");
        else p.tok = p.tok->next;
        if (is_punct(p.tok, ';')) p.tok = p.tok->next;            
      } else {
        parse_enumdef(&p, &prog);
      }
      continue;
    }
    if (is_ident(p.tok, "struct")) {
      seen_toplevel = true;
                                                                        
                                                                                 
      Token *sn = p.tok->next;
      Token *after = (sn && sn->kind == TK_IDENT) ? sn->next : NULL;
      if (after && is_punct(after, '{')) {
                                                                     
                                          
        while (p.tok->kind != TK_EOF && !is_punct(p.tok, '}')) p.tok = p.tok->next;
        if (p.tok->kind == TK_EOF) error_at(p.tok->loc, "结构体缺少右花括号 '}'");
        else p.tok = p.tok->next;
        continue;
      }
                                                                              
                                                      
                                                                  
      if (after) {
        Token *end = scan_declarator(after);
        if (end && (is_punct(end, ';') || is_punct(end, '=') || is_punct(end, ','))) {
          while (p.tok->kind != TK_EOF && !is_punct(p.tok, ';')) p.tok = p.tok->next;
          if (p.tok->kind == TK_EOF) error_at(p.tok->loc, "全局 struct 声明缺少 ';'");
          else p.tok = p.tok->next;
          continue;
        }
      }
      parse_funcdef_recover(&p, &prog, fi);                               
      fi++;
      continue;
    }
    if (!is_ident(p.tok, "void") && !is_ident(p.tok, "struct") && type_kw_of(p.tok) < 0)
      error_at(p.tok->loc, "顶层只允许 struct 定义、函数定义或全局变量声明"
                           "（int/int_64/char/double/uint_8/uint_32/uint_64/void 名称(...) "
                           "或同组类型 名称[= 常量];）");
    seen_toplevel = true;
                                           
    Token *nn = p.tok->next;
    if (nn && is_punct(nn, '*')) nn = nn->next;
                                                             
                                         
                                                      
    {
      Token *ft2 = p.tok->next;
      bool fhead2 = false;
      if (ft2 && is_punct(ft2, '(') && is_punct(ft2->next, '*')) fhead2 = true;
      if (ft2 && is_punct(ft2, '*') && is_punct(ft2->next, '*') && is_punct(ft2->next->next, '(')) fhead2 = true;
      if (fhead2) {
        while (p.tok->kind != TK_EOF && !is_punct(p.tok, ';')) p.tok = p.tok->next;
        if (p.tok->kind == TK_EOF) error_at(p.tok->loc, "全局函数指针声明缺少 ';'");
        else p.tok = p.tok->next;
        continue;
      }
    }
    if (nn && nn->kind == TK_IDENT && !is_keyword(nn)) {
      Token *after = scan_declarator(p.tok->next);
      if (after && (is_punct(after, ';') || is_punct(after, '=') || is_punct(after, ','))) {
        while (p.tok->kind != TK_EOF && !is_punct(p.tok, ';')) p.tok = p.tok->next;
        p.tok = p.tok->next;                                 
        continue;
      }
    }
    if (!nn || nn->kind != TK_IDENT || !nn->next || !is_punct(nn->next, '('))
      error_at(p.tok->loc, "顶层只允许 struct 定义、函数定义或全局变量声明"
                           "（int/int_64/char/double/uint_8/uint_32/uint_64/void 名称(...) "
                           "或同组类型 名称[= 常量];）");
    parse_funcdef_recover(&p, &prog, fi);                               
    fi++;
  }
                                             
                                      
  if (g_err_count == 0 && fi != prog.nfuncs)
    error_at(tok->loc, "内部错误：函数解析数与预扫描不一致");
                                                               
                                          
  if (g_err_count > 1)
    fprintf(stderr, "hlc: 共 %d 个错误，未生成产物\n", g_err_count);
  return prog;
}
