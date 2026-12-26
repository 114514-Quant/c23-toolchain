/* expr.h - shared interface of the integer expression interpreter.
 *
 * Pipeline: source text -> Lexer (expr_lex.c) -> AST (expr_parse.c)
 * -> evaluation against a variable environment.  All arithmetic is
 * integer-only; every failure is reported as a message plus offset.
 */
#ifndef EXPR_H
#define EXPR_H

#include <stddef.h>

typedef enum { TK_INT, TK_IDENT, TK_OP, TK_END, TK_BAD } TokKind;

typedef enum {
  OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW,
  OP_LP, OP_RP, OP_COMMA,
  OP_LT, OP_LE, OP_GT, OP_GE, OP_EQ, OP_NE,
  OP_AND, OP_OR, OP_NOT, OP_NEG
} OpKind;


typedef struct {
  TokKind kind;
  OpKind op;
  long num;
  char text[32];
  int pos;
} Token;

typedef struct {
  const char *src;
  size_t pos;
  Token cur;
  const char *err;
} Lexer;

typedef struct { char name[32]; long value; } Binding;

typedef struct {
  Binding bind[32];
  int count;
} Env;

void env_init(Env *e);
int env_get(const Env *e, const char *name, long *out);
void env_set(Env *e, const char *name, long value);

void lex_init(Lexer *lx, const char *src);
void lex_next(Lexer *lx);

typedef enum { ND_INT, ND_VAR, ND_UNOP, ND_BINOP, ND_CALL } NodeKind;

typedef struct Node Node;
struct Node {
  NodeKind kind;
  OpKind op;
  long num;
  char name[32];
  Node *argv[3];
  int argc;
  Node *child;
};

Node *expr_parse(Lexer *lx, const char **err);
void expr_free(Node *n);
long expr_eval(const Node *n, Env *env, const char **err);

#endif
