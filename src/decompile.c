#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flint.h"

//@fn 1 3abb9dbc8726b83b8505acfb4b83dabc2e39b1c07bdcec5019569ef8432cbfc0 #01708
static void dc_indent(FILE *f, int n) {
  while (n-- > 0) fputs("  ", f);
}

//@fn 1 3f980a8b348c1cc4515bd7c5aae2aa356a6701309d4e3b787a56e5b90d598b33 #01709
static const char *dc_ty(int ty) {
  switch (ty) {
    case TY_INT: return "int";
    case TY_PTR: return "ptr";
    case TY_ARR: return "array";
    case TY_STRUCT: return "struct";
    case TY_CHAR: return "char";
    case TY_DOUBLE: return "double";
    case TY_FUNCPTR: return "funcptr";
    case TY_INT64: return "int_64";
    case TY_UINT8: return "uint_8";
    case TY_UINT32: return "uint_32";
    case TY_UINT64: return "uint_64";
    default: return "?";
  }
}

//@fn 1 016c4540f81e992182b03e3cd4d9ce40e532a541c9dc0aa40bf6f2ab65cc1cb3 #01710
static const char *dc_var_name(FuncDef *fn, int slot) {
  if (!fn || !fn->dbg_vars) return NULL;
  for (int i = 0; i < fn->ndbg_vars; i++) {
    if (fn->dbg_vars[i].slot == slot || -fn->dbg_vars[i].slot == slot)
      return fn->dbg_vars[i].name;
  }
  return NULL;
}

//@fn 1 cdec526ab21f3eaefed3154d1d25520f213d2c43d4b62236ba5a636a14cc3fdf #01711
static const char *dc_global_name(Program *prog, int index) {
  if (!prog || index < 0 || index >= prog->nglobals) return NULL;
  return prog->globals[index].name;
}

//@fn 1 6b827a491403d876ccb5bb6c2755d4a00c556c2861b112c80fc7591ebbd5215f #01712
static void dc_str(FILE *f, const char *s) {
  fputc('"', f);
  if (s) {
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
      switch (*p) {
        case '"': fputs("\\\"", f); break;
        case '\\': fputs("\\\\", f); break;
        case '\n': fputs("\\n", f); break;
        case '\r': fputs("\\r", f); break;
        case '\t': fputs("\\t", f); break;
        default:
          if (*p < 0x20 || *p >= 0x7f) fprintf(f, "\\x%02X", *p);
          else fputc(*p, f);
      }
    }
  }
  fputc('"', f);
}

static void dc_expr(FILE *f, Program *prog, FuncDef *fn, Node *n);

//@fn 1 181528c0da2733aae17e097875992f1d935e2471f9474970bd1c4d007a28e5e5 #01713
static void dc_arg_list(FILE *f, Program *prog, FuncDef *fn, Node *a) {
  int first = 1;
  for (Node *x = a; x; x = x->next) {
    if (!first) fputs(", ", f);
    first = 0;
    dc_expr(f, prog, fn, x);
  }
}

//@fn 1 11746cd5fdf44b30e45e76c37030158c38d9bc621e9de537e72ae09bd76d0cbb #01714
static void dc_cast_type(FILE *f, Program *prog, Node *n) {
  if (n->ty == TY_STRUCT && n->struct_idx >= 0 && n->struct_idx < prog->nstructs)
    fprintf(f, "struct %s", prog->structs[n->struct_idx].name);
  else
    fputs(dc_ty(n->ty), f);
}

//@fn 1 4c8411ab18ad9ce37e163202d3dea6eafeb23cc4d9df42ba889b3edfb417ade9 #01715
static void dc_expr(FILE *f, Program *prog, FuncDef *fn, Node *n) {
  if (!n) { fputs("/* null */", f); return; }
  switch (n->kind) {
    case ND_NUM: fprintf(f, "%d", n->val); break;
    case ND_NUM64: fprintf(f, "%lld", n->lval); break;
    case ND_DBL: fprintf(f, "%g", n->dval); break;
    case ND_STR: dc_str(f, n->str); break;
    case ND_VAR: {
      const char *name = NULL;
      if (n->is_global) name = dc_global_name(prog, n->offset);
      else name = dc_var_name(fn, n->offset);
      if (name) fputs(name, f);
      else fprintf(f, "v_%d", n->offset);
      break;
    }
    case ND_FUNC_ADDR:
      if (prog && n->func_index >= 0 && n->func_index < prog->nfuncs)
        fprintf(f, "&%s", prog->funcs[n->func_index].name);
      else fputs("&?", f);
      break;
    case ND_ASSIGN:
      fputs("(", f); dc_expr(f, prog, fn, n->lhs); fputs(" = ", f);
      dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    case ND_ADD: case ND_SUB: case ND_MUL: case ND_DIV: case ND_MOD:
    case ND_BITAND: case ND_BITOR: case ND_BITXOR: case ND_SHL: case ND_SHR:
    case ND_EQ: case ND_NE: case ND_LT: case ND_LE: case ND_GT: case ND_GE:
    case ND_LOGAND: case ND_LOGOR: {
      const char *op = "?";
      switch (n->kind) {
        case ND_ADD: op = "+"; break; case ND_SUB: op = "-"; break;
        case ND_MUL: op = "*"; break; case ND_DIV: op = "/"; break;
        case ND_MOD: op = "%"; break; case ND_BITAND: op = "&"; break;
        case ND_BITOR: op = "|"; break; case ND_BITXOR: op = "^"; break;
        case ND_SHL: op = "<<"; break; case ND_SHR: op = ">>"; break;
        case ND_EQ: op = "=="; break; case ND_NE: op = "!="; break;
        case ND_LT: op = "<"; break; case ND_LE: op = "<="; break;
        case ND_GT: op = ">"; break; case ND_GE: op = ">="; break;
        case ND_LOGAND: op = "&&"; break; case ND_LOGOR: op = "||"; break;
        default: break;
      }
      fputs("(", f); dc_expr(f, prog, fn, n->lhs); fprintf(f, " %s ", op);
      dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    }
    case ND_ADD_ASSIGN: case ND_SUB_ASSIGN: case ND_MUL_ASSIGN:
    case ND_DIV_ASSIGN: case ND_MOD_ASSIGN: case ND_AND_ASSIGN:
    case ND_OR_ASSIGN: case ND_XOR_ASSIGN: case ND_SHL_ASSIGN: case ND_SHR_ASSIGN: {
      const char *op = "+=";
      switch (n->kind) {
        case ND_SUB_ASSIGN: op = "-="; break; case ND_MUL_ASSIGN: op = "*="; break;
        case ND_DIV_ASSIGN: op = "/="; break; case ND_MOD_ASSIGN: op = "%="; break;
        case ND_AND_ASSIGN: op = "&="; break; case ND_OR_ASSIGN: op = "|="; break;
        case ND_XOR_ASSIGN: op = "^="; break; case ND_SHL_ASSIGN: op = "<<="; break;
        case ND_SHR_ASSIGN: op = ">>="; break; default: break;
      }
      fputs("(", f); dc_expr(f, prog, fn, n->lhs); fprintf(f, " %s ", op);
      dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    }
    case ND_NEG: fputs("(-", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_BITNOT: fputs("(~", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_NOT: fputs("(!", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_PRE_INC: fputs("(++", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_PRE_DEC: fputs("(--", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_POST_INC: fputs("(", f); dc_expr(f, prog, fn, n->lhs); fputs("++)", f); break;
    case ND_POST_DEC: fputs("(", f); dc_expr(f, prog, fn, n->lhs); fputs("--)", f); break;
    case ND_POW: fputs("pow(", f); dc_expr(f, prog, fn, n->lhs); fputs(", ", f);
      dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    case ND_DEREF: fputs("(*", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_ADDR: fputs("(&", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_REF_BIND: fputs("(ref ", f); dc_expr(f, prog, fn, n->lhs);
      fputs(" = ", f); dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    case ND_SHARED_ACQUIRE: fputs("(share ", f); dc_expr(f, prog, fn, n->lhs);
      fputs(" = ", f); dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    case ND_TERN: fputs("(", f); dc_expr(f, prog, fn, n->lhs); fputs(" ? ", f);
      dc_expr(f, prog, fn, n->rhs); fputs(" : ", f); dc_expr(f, prog, fn, n->els);
      fputs(")", f); break;
    case ND_NEW: fprintf(f, "new int[%d]", n->val); break;
    case ND_STRUCT_ZERO: fputs("zero(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_STRUCT_COPY: fputs("copy(", f); dc_expr(f, prog, fn, n->lhs);
      fputs(", ", f); dc_expr(f, prog, fn, n->rhs); fputs(")", f); break;
    case ND_CAST: fputs("((", f); dc_cast_type(f, prog, n); fputs(")", f);
      dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_I2D: fputs("to_double(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_D2I: fputs("to_int(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_I2L: fputs("to_int64(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_L2I: fputs("to_int32(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_U2L: fputs("to_uint64(", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f); break;
    case ND_CALL: {
      if (n->func_index >= 0 && n->func_index < prog->nfuncs)
        fputs(prog->funcs[n->func_index].name, f);
      else {
        fputs("(*", f); dc_expr(f, prog, fn, n->lhs); fputs(")", f);
      }
      fputc('(', f); dc_arg_list(f, prog, fn, n->rhs); fputc(')', f);
      break;
    }
    case ND_APICALL: {
      if (prog && n->api_index >= 0 && n->api_index < prog->napis)
        fputs(prog->apis[n->api_index].name, f);
      else
        fputs("api?", f);
      fputc('(', f); dc_arg_list(f, prog, fn, n->rhs); fputc(')', f);
      break;
    }
    default:
      fprintf(f, "/* ast%02d */", (int)n->kind);
      break;
  }
}

//@fn 1 0a98d27c97f3e08bda45cf50ab7c0ddc7f12c02ceffe8c10d7d3d35af5788765 #01716
static void dc_inline_stmt(FILE *f, Program *prog, FuncDef *fn, Node *n) {
  if (!n) return;
  if (n->kind == ND_EXPR_STMT) dc_expr(f, prog, fn, n->lhs);
  else dc_expr(f, prog, fn, n);
}

//@fn 1 4c5b20d074169a7d656181da8409770b5dd7420f163d838734b0d7442656cc29 #01717
static void dc_stmt(FILE *f, Program *prog, FuncDef *fn, Node *n, int ind) {
  if (!n) { dc_indent(f, ind); fputs("/* empty */\n", f); return; }
  if (n->line > 0) {
    dc_indent(f, ind);
    fprintf(f, "/* line %d */\n", n->line);
  }
  switch (n->kind) {
    case ND_BLOCK:
      dc_indent(f, ind); fputs("{\n", f);
      for (Node *s = n->rhs; s; s = s->next) dc_stmt(f, prog, fn, s, ind + 1);
      dc_indent(f, ind); fputs("}\n", f);
      break;
    case ND_EXPR_STMT:
      dc_indent(f, ind); dc_expr(f, prog, fn, n->lhs); fputs(";\n", f);
      break;
    case ND_RETURN:
      dc_indent(f, ind); fputs("return", f);
      if (n->lhs) { fputc(' ', f); dc_expr(f, prog, fn, n->lhs); }
      fputs(";\n", f);
      break;
    case ND_IF:
      dc_indent(f, ind); fputs("if (", f); dc_expr(f, prog, fn, n->lhs); fputs(")\n", f);
      dc_stmt(f, prog, fn, n->rhs, ind + 1);
      if (n->els) {
        dc_indent(f, ind); fputs("else\n", f);
        dc_stmt(f, prog, fn, n->els, ind + 1);
      }
      break;
    case ND_WHILE:
      dc_indent(f, ind); fputs("while (", f); dc_expr(f, prog, fn, n->lhs); fputs(")\n", f);
      dc_stmt(f, prog, fn, n->rhs, ind + 1);
      break;
    case ND_FOR:
      dc_indent(f, ind); fputs("for (", f);
      dc_inline_stmt(f, prog, fn, n->init);
      fputs("; ", f); dc_expr(f, prog, fn, n->cond);
      fputs("; ", f); dc_inline_stmt(f, prog, fn, n->inc);
      fputs(")\n", f);
      dc_stmt(f, prog, fn, n->rhs, ind + 1);
      break;
    case ND_SWITCH:
      dc_indent(f, ind); fputs("switch (", f); dc_expr(f, prog, fn, n->lhs);
      fputs(") {\n", f);
      for (Node *s = n->rhs; s; s = s->next) dc_stmt(f, prog, fn, s, ind + 1);
      dc_indent(f, ind); fputs("}\n", f);
      break;
    case ND_CASE:
      dc_indent(f, ind);
      if (n->is_default) fputs("default:\n", f);
      else fprintf(f, "case %d:\n", n->val);
      break;
    case ND_BREAK: dc_indent(f, ind); fputs("break;\n", f); break;
    case ND_CONTINUE: dc_indent(f, ind); fputs("continue;\n", f); break;
    default:
      dc_indent(f, ind); dc_expr(f, prog, fn, n); fputs(";\n", f);
      break;
  }
}

//@fn 1 ba53e0d85b1ef2f1e7fbb77e5f30bda35336c1b8048a83ff838967a38ba23f87 #01718
static void dc_function_header(FILE *f, Program *prog, FuncDef *fn) {
  fputs("fn ", f); fputs(fn->name ? fn->name : "?", f);
  fputc('(', f);
  int first = 1;
  if (fn->dbg_vars) {
    for (int i = 0; i < fn->ndbg_vars; i++) {
      if (fn->dbg_vars[i].kind != 1) continue;
      if (!first) fputs(", ", f);
      first = 0;
      fprintf(f, "%s: %s", fn->dbg_vars[i].name ? fn->dbg_vars[i].name : "?",
              fn->dbg_vars[i].type);
    }
  }
  fputc(')', f);
  if (!fn->ret_void) fprintf(f, " -> %s", dc_ty(fn->ret_ty));
  fputs(" {\n", f);
  if (fn->dbg_vars) {
    for (int i = 0; i < fn->ndbg_vars; i++) {
      if (fn->dbg_vars[i].kind == 1) continue;
      fprintf(f, "  /* var %s: %s @ %d */\n",
              fn->dbg_vars[i].name ? fn->dbg_vars[i].name : "?",
              fn->dbg_vars[i].type, fn->dbg_vars[i].slot);
    }
  }
}

//@fn 1 882b366aa6e9e85e5a016d19797e042bbbc2122e0c07fb7002fd74b3bd1ec00f #01719
int decompile_write(Program *prog, GenResult *gen, const char *path, const char *exe_name) {
  FILE *f = fopen(path, "wb");
  if (!f) {
    fprintf(stderr, "hlc: cannot write %s\n", path);
    return 0;
  }
  fprintf(f, "// FLINT decompiled view (compiler IR)\n// exe: %s\n", exe_name ? exe_name : "?");
  fprintf(f, "// globals: %d\n", prog->nglobals);
  for (int g = 0; g < prog->nglobals; g++) {
    GlobalVar *gv = &prog->globals[g];
    fprintf(f, "// global %s ty=%d size=%d offset=%d arr=%d elem=%d\n",
            gv->name ? gv->name : "?", gv->ty, gv->size, gv->doff,
            gv->arr_len, gv->elem_ty);
  }
  for (int i = 0; i < prog->nfuncs; i++) {
    FuncDef *fn = &prog->funcs[i];
    unsigned long long start = 0, end = 0, entry = 0, exitp = 0;
    for (int k = 0; k < gen->ndbg_funcs; k++) {
      if (gen->dbg_funcs[k].name && fn->name &&
          strcmp(gen->dbg_funcs[k].name, fn->name) == 0) {
        start = 0x140000000ULL + FLINT_TEXT_RVA + gen->dbg_funcs[k].off;
        end = start + gen->dbg_funcs[k].len;
        entry = start + gen->dbg_funcs[k].prolog_len;
        exitp = start + gen->dbg_funcs[k].epilog_off;
        break;
      }
    }
    fprintf(f, "\n// @0x%llX..0x%llX entry=0x%llX exit=0x%llX\n",
            start, end, entry, exitp);
    dc_function_header(f, prog, fn);
    for (Node *s = fn->body; s; s = s->next) dc_stmt(f, prog, fn, s, 1);
    fputs("}\n", f);
  }
  fclose(f);
  return 1;
}
