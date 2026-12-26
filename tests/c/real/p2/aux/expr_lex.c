/* expr_lex.c - tokenizer: integers, identifiers, operators. */
#include "expr.h"

static int is_digit(char c) { return c >= '0' && c <= '9'; }
static int is_alpha(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static void make_op(Lexer *lx, OpKind op, int pos, int len) {
  lx->cur.kind = TK_OP;
  lx->cur.op = op;
  lx->cur.num = 0;
  lx->cur.text[0] = '\0';
  lx->cur.pos = pos;
  lx->pos += (size_t)len;
}

void lex_init(Lexer *lx, const char *src) {
  lx->src = src;
  lx->pos = 0;
  lx->err = 0;
  lx->cur.kind = TK_BAD;
  lx->cur.op = OP_LP;
  lx->cur.num = 0;
  lx->cur.text[0] = '\0';
  lx->cur.pos = 0;
  lex_next(lx);
}

void lex_next(Lexer *lx) {
  const char *s = lx->src;
  int pos;
  char c;
  while (s[lx->pos] == ' ' || s[lx->pos] == '\t' || s[lx->pos] == '\n')
    lx->pos++;
  pos = (int)lx->pos;
  c = s[lx->pos];
  if (c == '\0') {
    lx->cur.kind = TK_END;
    lx->cur.pos = pos;
    return;
  }
  if (is_digit(c)) {
    long v = 0;
    while (is_digit(s[lx->pos])) {
      v = v * 10 + (s[lx->pos] - '0');
      lx->pos++;
    }
    lx->cur.kind = TK_INT;
    lx->cur.num = v;
    lx->cur.pos = pos;
    return;
  }
  if (is_alpha(c)) {
    int n = 0;
    while (is_alpha(s[lx->pos]) || is_digit(s[lx->pos])) {
      if (n < 31)
        lx->cur.text[n++] = s[lx->pos];
      lx->pos++;
    }
    lx->cur.text[n] = '\0';
    lx->cur.kind = TK_IDENT;
    lx->cur.pos = pos;
    return;
  }
  if (c == '&' && s[lx->pos + 1] == '&') { make_op(lx, OP_AND, pos, 2); return; }
  if (c == '|' && s[lx->pos + 1] == '|') { make_op(lx, OP_OR, pos, 2); return; }
  if (c == '=' && s[lx->pos + 1] == '=') { make_op(lx, OP_EQ, pos, 2); return; }
  if (c == '!' && s[lx->pos + 1] == '=') { make_op(lx, OP_NE, pos, 2); return; }
  if (c == '<' && s[lx->pos + 1] == '=') { make_op(lx, OP_LE, pos, 2); return; }
  if (c == '>' && s[lx->pos + 1] == '=') { make_op(lx, OP_GE, pos, 2); return; }
  switch (c) {
  case '+': make_op(lx, OP_ADD, pos, 1); return;
  case '-': make_op(lx, OP_SUB, pos, 1); return;
  case '*': make_op(lx, OP_MUL, pos, 1); return;
  case '/': make_op(lx, OP_DIV, pos, 1); return;
  case '%': make_op(lx, OP_MOD, pos, 1); return;
  case '^': make_op(lx, OP_POW, pos, 1); return;
  case '(': make_op(lx, OP_LP, pos, 1); return;
  case ')': make_op(lx, OP_RP, pos, 1); return;
  case ',': make_op(lx, OP_COMMA, pos, 1); return;
  case '<': make_op(lx, OP_LT, pos, 1); return;
  case '>': make_op(lx, OP_GT, pos, 1); return;
  case '!': make_op(lx, OP_NOT, pos, 1); return;
  default: break;
  }
  lx->cur.kind = TK_BAD;
  lx->cur.pos = pos;
  lx->err = "bad character";
}
