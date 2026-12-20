                                
                                
                                         
                                      
  
                         
                                                

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flint.h"
#include "diag_ids.h"                                                  
#include "diag_help.h"                                           

                                 
                               
                                                            
                                                                      
                                                  
int g_err_count = 0;
int g_err_recovering = 0;
jmp_buf g_err_jb;

                                     
static char *current_input;
static int current_line;
static char *current_file;                               

                                                        
                                                            
                                               
typedef struct { char *start; char *end; char *file; } SrcSpan;
static SrcSpan src_spans[64];
static int n_src_spans = 0;

                                         
                                                               
                                    
                                                   
//@fn 1 48eb811fcfafd5e99f03f17b89a6523128e6c333901d0c1689a1c482ac8a25fc #01692
static int span_of(char *loc) {
  if (!loc) return -1;
  for (int i = 0; i < n_src_spans; i++)
    if (loc >= src_spans[i].start && loc < src_spans[i].end) return i;
  return -1;
}

//@fn 1 9600337daa39065488978ac168c28826502d0f350222fb235ba93915f362fffb #01693
int src_file_index_of(char *loc) { return span_of(loc); }

//@fn 1 fc14db90e52d2f51fd2cf9e7700e33c2d0450e6d176109dfddd0b76579fbf44e #01694
int src_line_of(char *loc) {
  int si = span_of(loc);
  if (si < 0) return 1;                                              
  char *base = src_spans[si].start;
  if (loc < base) return 1;
  int line = 1;
  for (char *p = base; p < loc; p++)
    if (*p == '\n') line++;
  return line;
}

//@fn 1 d130de571370bf312a356d75dd8f80e92e1104da36e6cab11ea4c8ea27cab6b2 #01695
int src_file_count(void) { return n_src_spans; }

//@fn 1 e5c5ec7a27a3b04514b9b24aa8ab75f7820357ef623b9e8e3f1c45adf761be47 #01696
char *src_file_name(int i) {
  if (i < 0 || i >= n_src_spans) return NULL;
  return src_spans[i].file;
}


                      
                                                                      
                                        
                                  
                                                
                           
                                                  
//@fn 1 5e2055187ce9b2002d933adaecb607b17ba99da1f3557cf627299fe8750b6680 #01697
static const char *diag_id_for(const char *msg) {
                                                           
                                                
                                           
  for (int i = 0; i < DIAG_ID_COUNT; i++)
    if (strcmp(DIAG_ID_TABLE[i].msg, msg) == 0) return DIAG_ID_TABLE[i].id;
  return NULL;
}

                    
//@fn 1 b003857dc64931f9c1c9ced1effffc305faf8a629ad64dedc78c8f04aeb00a69 #01698
static void verror_at(char *loc, char *fmt, va_list ap) {
                                      
  char *input = current_input;
  char *file = current_file;
  for (int i = 0; i < n_src_spans; i++) {
    if (loc >= src_spans[i].start && loc < src_spans[i].end) {
      input = src_spans[i].start;
      file = src_spans[i].file;
      break;
    }
  }

                          
  char *line_start = loc;
  while (line_start > input && line_start[-1] != '\n') line_start--;
  char *line_end = loc;
  while (*line_end && *line_end != '\n') line_end++;

  int line_no = 1;
  for (char *p = input; p < line_start; p++)
    if (*p == '\n') line_no++;
  int col = (int)(loc - line_start) + 1;                             

                      
                                                     
                                           
                                                                  
  const char *diag_id = NULL;
  if (fmt[0] == '%' && fmt[1] == 's' && fmt[2] == '\0') {
    va_list ap2;
    va_copy(ap2, ap);
    char *text = va_arg(ap2, char *);
    va_end(ap2);
    diag_id = diag_id_for(text);
  } else {
    diag_id = diag_id_for(fmt);
  }

                                             
  if (file)
    fprintf(stderr, "hlc 编译错误（%s 第 %d 行第 %d 列）:\n", file, line_no, col);
  else
    fprintf(stderr, "hlc 编译错误（第 %d 行第 %d 列）:\n", line_no, col);
  fprintf(stderr, "  %.*s\n", (int)(line_end - line_start), line_start);
  fprintf(stderr, "  %*s^\n", (int)(loc - line_start), "");
  fprintf(stderr, "  ");
  vfprintf(stderr, fmt, ap);
  if (diag_id) {
    fprintf(stderr, "  %s", diag_id);                        
                                                     
                                   
    const DiagHelpEntry *h = diag_help_for(diag_id);
    if (h) fprintf(stderr, "\n  怎么改：%s", h->fix);
  }
  fprintf(stderr, "\n");
}

                             
                                                              
                  
                                                            
                                                  
                                                    
//@fn 1 e98b5df9177b6ccdc2de61b7dcb01ecb282664f3c7a98ee3e7979a592c995b7f #01699
void error_at(char *loc, char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  verror_at(loc, fmt, ap);                             
  va_end(ap);
  g_err_count++;
  if (g_err_recovering) longjmp(g_err_jb, 1);
  exit(1);
}

//@fn 1 ea350a122e05a848267a5a1bd28d96fc6cfe61bbbbd048a41653bac0ca513192 #01700
void error(char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
                                                               
                              
  const char *diag_id = diag_id_for(fmt);
  fprintf(stderr, "hlc 错误: ");
  vfprintf(stderr, fmt, ap);
  if (diag_id) {
    fprintf(stderr, "  %s", diag_id);
    const DiagHelpEntry *h = diag_help_for(diag_id);                     
    if (h) fprintf(stderr, "\n  怎么改：%s", h->fix);
  }
  fprintf(stderr, "\n");
  va_end(ap);
  g_err_count++;
  if (g_err_recovering) longjmp(g_err_jb, 1);
  exit(1);
}

            
//@fn 1 b71ee818e1bea0c540ee68dfe16d4d6bc54d0268952ae13bbca333af5e002a77 #01701
static bool startswith(char *p, char *q) {
  return strncmp(p, q, strlen(q)) == 0;
}

               
//@fn 1 39084c5df69e9c26b76567842649f6a4bee34e208cb5d74fc8b0d78e0328e23f #01702
static bool is_ident1(char c) {
  return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}
                    
//@fn 1 7fdea7e5240194cb7b33d8bab6994ffb6ad00502e734d3e62ad5d6665234670e #01703
static bool is_ident2(char c) {
  return is_ident1(c) || ('0' <= c && c <= '9');
}

//@fn 1 0b3c4f1347a840525c5891f6b7d34389fef0dcd372daeda54a2cad3ccbed5a89 #01704
static Token *new_token(TokenKind kind, char *start, char *end) {
  Token *tok = calloc(1, sizeof(Token));
  tok->kind = kind;
  tok->loc = start;
  tok->len = (int)(end - start);
  tok->line = current_line;                       
  return tok;
}

                                                                
//@fn 1 6fa2e75ea68497ce6fd5f00ec71fc245e06ba811bc173b7fd1ece965c74a484c #01705
static char *parse_escape(char *loc, char *buf, unsigned char *out) {
  char c = buf[1];
  buf += 2;
  switch (c) {
    case 'n': *out = '\n'; return buf;
    case 't': *out = '\t'; return buf;
    case 'r': *out = '\r'; return buf;
    case '0': *out = '\0'; return buf;
    case '\\': *out = '\\'; return buf;
    case '\'': *out = '\''; return buf;
    case '"': *out = '"'; return buf;
    case 'x': {
      int v = 0, n = 0;
      while (n < 2 && isxdigit((unsigned char)*buf)) {
        unsigned char h = (unsigned char)*buf++;
        v = v * 16 + (isdigit(h) ? h - '0' : (h | 0x20) - 'a' + 10);
        n++;
      }
      if (n == 0) error_at(buf - 1, "\\x 后需跟 1-2 位十六进制数字");
      *out = (unsigned char)v;
      return buf;
    }
    default:
      error_at(loc, "未知转义 '\\%c'", c);
  }
  return buf;
}

                 
//@fn 1 7228bb2111e7040110fac0eb28244de1367921d29c1fae0318286f839aab047b #01706
Token *tokenize(char *p, char *filename) {
                                     
  size_t n = strlen(p) + 1;
  char *buf = malloc(n);
  strcpy(buf, p);

                                                                   
                                                           
  bool bom = n >= 4 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF;
  if (bom) buf += 3;

  current_input = buf;
  current_file = filename;                      
  current_line = 1;

                                                  
                                        
  if (n_src_spans < 64) {
    src_spans[n_src_spans].start = buf;
    src_spans[n_src_spans].end = buf + (n - (bom ? 3 : 0));                               
    src_spans[n_src_spans].file = filename;
    n_src_spans++;
  }

  Token head = {0};            
  Token *cur = &head;

  while (*buf) {
                                       
    if (*buf == '\n') { current_line++; buf++; continue; }

                    
    if (isspace((unsigned char)*buf)) { buf++; continue; }

             
    if (startswith(buf, "//")) {
      buf += 2;
      while (*buf && *buf != '\n') buf++;
      continue;
    }

                
    if (startswith(buf, "/*")) {
      char *q = strstr(buf + 2, "*/");
      if (!q) error_at(buf, "块注释未闭合");
                     
      for (char *t = buf; t < q + 2; t++)
        if (*t == '\n') current_line++;
      buf = q + 2;
      continue;
    }

                                                 
    if (isdigit((unsigned char)*buf)) {
      char *start = buf;
      int base = 10;
      if (buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X')) {
        buf += 2;
        if (!isxdigit((unsigned char)*buf))
          error_at(start, "0x 后需跟十六进制数字");
        base = 16;
      }
                                      
                                                                              
                                                     
                                                                           
                                                                        
                                        
                                                                       
                                                    
                                                                    
                                                                           
      bool is_hex = (base == 16);
      long long v = 0;
      unsigned long long uv = 0;                                               
      if (is_hex) {
                                                                
        errno = 0;
        uv = strtoull(buf, &buf, 16);
        if (errno == ERANGE)
          error_at(start, "十六进制字面量超出 64 位范围（最多 16 位十六进制数字）");
        v = (long long)uv;
      } else {
        errno = 0;
        v = strtoll(buf, &buf, 10);
        if (errno == ERANGE)
          error_at(start, "十进制整数字面量超出 64 位有符号范围"
                          "（INT64_MAX = 9223372036854775807；写 INT64_MIN 请写 -9223372036854775807 - 1）");
      }
                                                       
      bool force64 = false;
      if (*buf == 'L' || *buf == 'l') { force64 = true; buf++; }
                                                  
                                                   
                                   
                                
                                                
      bool is_float = false;
      if (base == 10) {
        if (*buf == '.' && isdigit((unsigned char)buf[1])) {
          is_float = true;
        } else if ((*buf == 'e' || *buf == 'E')
                   && (isdigit((unsigned char)buf[1])
                       || ((buf[1] == '+' || buf[1] == '-') && isdigit((unsigned char)buf[2])))) {
          is_float = true;
        }
      }
      if (is_float) {
        buf = start;                                                            
        errno = 0;
        double dv = strtod(buf, &buf);
        if (errno == ERANGE) error_at(start, "浮点字面量超出 double 范围");
                                                        
        if (is_ident2(*buf) || *buf == '.') error_at(start, "浮点字面量后不能直接跟标识符或小数点");
        Token *dtok = new_token(TK_DBL, start, buf);
        dtok->dval = dv;
        cur = cur->next = dtok;
        continue;
      }
                                                                       
                                                                                
                                    
      bool out_of_32 = is_hex ? (uv > 0xFFFFFFFFULL) : (v > 0x7FFFFFFFLL);
      if (force64 || out_of_32) {
        Token *tok = new_token(TK_NUM64, start, buf);
        tok->lval = v;
        cur = cur->next = tok;
        continue;
      }
      Token *tok = new_token(TK_NUM, start, buf);
      tok->val = is_hex ? (int)(uint32_t)uv : (int)v;
      cur = cur->next = tok;
      continue;
    }

                                
                                                                
                                                            
    if (is_ident1(*buf)) {
      char *start = buf;
      buf++;
      while (is_ident2(*buf)) buf++;
      while (buf[0] == ':' && buf[1] == ':' && is_ident1(buf[2])) {
        buf += 2;
        while (is_ident2(*buf)) buf++;
      }
      cur = cur->next = new_token(TK_IDENT, start, buf);
      continue;
    }

                                                
    if (*buf == '"') {
      char *start = buf;
      buf++;
      size_t cap = 16, len = 0;
      char *s = malloc(cap);
      for (;;) {
        if (*buf == '"') { buf++; break; }
        if (*buf == '\0' || *buf == '\n')
          error_at(start, "字符串未闭合（字符串不能跨行）");
        unsigned char byte;
        if (*buf == '\\') buf = parse_escape(start, buf, &byte);
        else byte = (unsigned char)*buf++;
        if (len + 1 > cap) { cap *= 2; s = realloc(s, cap); }
        s[len++] = (char)byte;
      }
      Token *tok = new_token(TK_STR, start, buf);
      tok->sval = s;
      tok->slen = (int)len;
      cur = cur->next = tok;
      continue;
    }

                                            
    if (*buf == '\'') {
      char *start = buf;
      buf++;
      unsigned char byte;
      if (*buf == '\\') buf = parse_escape(start, buf, &byte);
      else if (*buf == '\'' || *buf == '\0' || *buf == '\n')
        error_at(start, "字符字面量缺少内容");
      else byte = (unsigned char)*buf++;
      if (*buf != '\'')
        error_at(buf, "字符字面量只能含一个字符");
      buf++;
      Token *tok = new_token(TK_NUM, start, buf);
      tok->val = byte;
      cur = cur->next = tok;
      continue;
    }

                                      
    static char *three_chars[] = { "<<=", ">>=" };
    bool three = false;
    for (int i = 0; i < 2; i++) {
      if (startswith(buf, three_chars[i])) {
        cur = cur->next = new_token(TK_PUNCT, buf, buf + 3);
        buf += 3;
        three = true;
        break;
      }
    }
    if (three) continue;

                                         
                                                                 
                                                            
    static char *two_chars[] = { "==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=", "->", "<<", ">>", "&=", "|=", "^=", "^^" };
    bool two = false;
    for (int i = 0; i < 20; i++) {
      if (startswith(buf, two_chars[i])) {
        cur = cur->next = new_token(TK_PUNCT, buf, buf + 2);
        buf += 2;
        two = true;
        break;
      }
    }
    if (two) continue;

                                                         
                                                             
                                                            
                                                                                          
    static char one_chars[] = "+-*/%(){};,&[]=<>!.^~|?:";
    if (strchr(one_chars, *buf)) {
      cur = cur->next = new_token(TK_PUNCT, buf, buf + 1);
      buf++;
      continue;
    }

    error_at(buf, "无法识别的字符 '%c' (0x%02x)", *buf, (unsigned char)*buf);
  }

  cur->next = new_token(TK_EOF, buf, buf);
  return head.next;
}
