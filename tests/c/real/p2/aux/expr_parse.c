/* expr_parse.c - recursive-descent parser, evaluator, variable env. */
#include "expr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Node *node_new(NodeKind kind) {
  Node *n = calloc(1, sizeof *n);
  if (!n) {
    printf("out of memory\n");
    exit(1);
  }
  n->kind = kind;
  return n;
}

void env_init(Env *e) {
  memset(e, 0, sizeof *e);
}

int env_get(const Env *e, const char *name, long *out) {
  int i;
  for (i = 0; i < e->count; i++)
    if (strcmp(e->bind[i].name, name) == 0) {
      *out = e->bind[i].value;
      return 1;
    }
  return 0;
}

void env_set(Env *e, const char *name, long value) {
  int i;
  for (i = 0; i < e->count; i++)
    if (strcmp(e->bind[i].name, name) == 0) {
      e->bind[i].value = value;
      return;
    }
  if (e->count < 32) {
    strncpy(e->bind[e->count].name, name, 31);
    e->bind[e->count].name[31] = '\0';
    e->bind[e->count].value = value;
    e->count++;
  }
}

static Node *parse_bin(Lexer *lx, int minprec, const char **err);

static Node *parse_primary(Lexer *lx, const char **err) {
  Token t = lx->cur;
  Node *n;
  if (t.kind == TK_INT) {
    lex_next(lx);
    n = node_new(ND_INT);
    n->num = t.num;
    return n;
  }
  if (t.kind == TK_IDENT) {
    lex_next(lx);
    if (lx->cur.kind == TK_OP && lx->cur.op == OP_LP) {
      Node *call;
      int argc = 0;
      lex_next(lx);
      call = node_new(ND_CALL);
      strncpy(call->name, t.text, 31);
      call->name[31] = '\0';
      if (!(lx->cur.kind == TK_OP && lx->cur.op == OP_RP)) {
        for (;;) {
          Node *a = parse_bin(lx, 1, err);
          if (!a) {
            expr_free(call);
            return NULL;
          }
          if (argc < 3)
            call->argv[argc++] = a;
          else
            expr_free(a);
          if (lx->cur.kind == TK_OP && lx->cur.op == OP_COMMA) {
            lex_next(lx);
            continue;
          }
          break;
        }
      }
      if (!(lx->cur.kind == TK_OP && lx->cur.op == OP_RP)) {
        *err = "expected )";
        expr_free(call);
        return NULL;
      }
      lex_next(lx);
      call->argc = argc;
      return call;
    }
    n = node_new(ND_VAR);
    strncpy(n->name, t.text, 31);
    n->name[31] = '\0';
    return n;
  }
  if (t.kind == TK_OP && t.op == OP_LP) {
    lex_next(lx);
    n = parse_bin(lx, 1, err);
    if (!n)
      return NULL;
    if (!(lx->cur.kind == TK_OP && lx->cur.op == OP_RP)) {
      *err = "expected )";
      expr_free(n);
      return NULL;
    }
    lex_next(lx);
    return n;
  }
  *err = "expected expression";
  return NULL;
}

static Node *parse_unary(Lexer *lx, const char **err) {
  if (lx->cur.kind == TK_OP &&
      (lx->cur.op == OP_SUB || lx->cur.op == OP_NOT)) {
    OpKind op = lx->cur.op;
    Node *n, *c;
    lex_next(lx);
    c = parse_unary(lx, err);
    if (!c)
      return NULL;
    n = node_new(ND_UNOP);
    n->op = (op == OP_SUB) ? OP_NEG : OP_NOT;
    n->child = c;
    return n;
  }
  return parse_primary(lx, err);
}

static int op_prec(OpKind op) {
  switch (op) {
  case OP_OR: return 1;
  case OP_AND: return 2;
  case OP_EQ: case OP_NE: return 3;
  case OP_LT: case OP_LE: case OP_GT: case OP_GE: return 4;
  case OP_ADD: case OP_SUB: return 5;
  case OP_MUL: case OP_DIV: case OP_MOD: return 6;
  case OP_POW: return 7;
  default: return 0;
  }
}

static Node *parse_bin(Lexer *lx, int minprec, const char **err) {
  Node *left = parse_unary(lx, err);
  if (!left)
    return NULL;
  for (;;) {
    int prec;
    OpKind op;
    Node *right, *bin;
    if (lx->cur.kind != TK_OP)
      break;
    prec = op_prec(lx->cur.op);
    if (prec == 0 || prec < minprec)
      break;
    op = lx->cur.op;
    lex_next(lx);
    right = parse_bin(lx, op == OP_POW ? prec : prec + 1, err);
    if (!right) {
      expr_free(left);
      return NULL;
    }
    bin = node_new(ND_BINOP);
    bin->op = op;
    bin->argv[0] = left;
    bin->argv[1] = right;
    bin->argc = 2;
    left = bin;
  }
  return left;
}

Node *expr_parse(Lexer *lx, const char **err) {
  Node *n = parse_bin(lx, 1, err);
  if (!n)
    return NULL;
  if (lx->cur.kind != TK_END) {
    *err = "unexpected trailing input";
    expr_free(n);
    return NULL;
  }
  return n;
}

void expr_free(Node *n) {
  int i;
  if (!n)
    return;
  for (i = 0; i < 3; i++)
    expr_free(n->argv[i]);
  expr_free(n->child);
  free(n);
}

static long ipow(long base, long exp, const char **err) {
  long r = 1;
  if (exp < 0) {
    *err = "negative exponent";
    return 0;
  }
  while (exp > 0) {
    if (exp & 1)
      r *= base;
    base *= base;
    exp >>= 1;
  }
  return r;
}

long expr_eval(const Node *n, Env *env, const char **err) {
  long a = 0, b = 0, v[3] = {0, 0, 0};
  int i;
  if (*err)
    return 0;
  switch (n->kind) {
  case ND_INT:
    return n->num;
  case ND_VAR:
    if (!env_get(env, n->name, &a)) {
      *err = "undefined variable";
      return 0;
    }
    return a;
  case ND_UNOP:
    a = expr_eval(n->child, env, err);
    if (*err)
      return 0;
    return (n->op == OP_NEG) ? -a : (a == 0 ? 1 : 0);
  case ND_BINOP:
    a = expr_eval(n->argv[0], env, err);
    if (*err)
      return 0;
    if (n->op == OP_AND && a == 0)
      return 0;
    if (n->op == OP_OR && a != 0)
      return 1;
    b = expr_eval(n->argv[1], env, err);
    if (*err)
      return 0;
    switch (n->op) {
    case OP_ADD: return a + b;
    case OP_SUB: return a - b;
    case OP_MUL: return a * b;
    case OP_DIV:
      if (b == 0) {
        *err = "division by zero";
        return 0;
      }
      return a / b;
    case OP_MOD:
      if (b == 0) {
        *err = "modulo by zero";
        return 0;
      }
      return a % b;
    case OP_POW: return ipow(a, b, err);
    case OP_LT: return a < b;
    case OP_LE: return a <= b;
    case OP_GT: return a > b;
    case OP_GE: return a >= b;
    case OP_EQ: return a == b;
    case OP_NE: return a != b;
    case OP_AND: return b != 0;
    case OP_OR: return b != 0;
    default:
      *err = "bad operator";
      return 0;
    }
  case ND_CALL:
    for (i = 0; i < n->argc; i++) {
      v[i] = expr_eval(n->argv[i], env, err);
      if (*err)
        return 0;
    }
    if (strcmp(n->name, "abs") == 0 && n->argc == 1)
      return v[0] < 0 ? -v[0] : v[0];
    if (strcmp(n->name, "min") == 0 && n->argc == 2)
      return v[0] < v[1] ? v[0] : v[1];
    if (strcmp(n->name, "max") == 0 && n->argc == 2)
      return v[0] > v[1] ? v[0] : v[1];
    if (strcmp(n->name, "abs") == 0 || strcmp(n->name, "min") == 0 ||
        strcmp(n->name, "max") == 0)
      *err = "bad argument count";
    else
      *err = "unknown function";
    return 0;
  default:
    *err = "bad node";
    return 0;
  }
}
