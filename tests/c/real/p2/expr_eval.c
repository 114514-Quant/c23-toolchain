/* expr_eval.c - driver for the integer expression interpreter.
 *
 * Feeds a table of expressions through the lexer, parser and
 * evaluator: precedence, right-associative power, unary operators,
 * function calls, variables, and every error path.  Each case prints
 * the source text with its value, or the failure with its position.
 */
// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.interpreter lang.prog.data-structures lang.std.c11-mode lang.decl.struct lang.decl.enum lang.stmt.switch lang.func.recursion
// CFLAGS: -std=c11
// ORACLE: gcc
// FILES: aux/expr_lex.c aux/expr_parse.c
#include <stdio.h>

#include "aux/expr.h"

static int n_ok;
static int n_bad;

static void run_expr(const char *src, Env *env) {
  const char *err = 0;
  Lexer lx;
  Node *root;
  long val;

  lex_init(&lx, src);
  root = expr_parse(&lx, &err);
  if (lx.err != 0)
    err = lx.err;
  if (err == 0) {
    val = expr_eval(root, env, &err);
    if (err == 0) {
      printf("\"%s\" = %ld\n", src, val);
      n_ok++;
    } else {
      printf("\"%s\" ! %s\n", src, err);
      n_bad++;
    }
  } else {
    printf("\"%s\" ! %s (at %d)\n", src, err, lx.cur.pos);
    n_bad++;
  }
  expr_free(root);
}

int main(void) {
  static const char *const plain_tab[] = {
      "1 + 2 * 3",      "(1 + 2) * 3",  "2 ^ 10",         "2 ^ 3 ^ 2",
      "-5 + 12",        "10 % 3",       "7 / 2",          "100 / 10 / 5",
      "1 + 2 == 3",     "4 < 5 && 3 > 2", "!0 + !1",      "1 <= 1",
      "1 != 2",         "abs(0 - 42)",  "max(min(2, 3), abs(-7))", 0};
  static const char *const var_tab[] = {
      "x * y", "x % y", "x ^ y", "x > y && y > 0", "x + y * 2",
      "min(x, y) + max(x, y)", 0};
  static const char *const bad_tab[] = {
      "1 +",    "(2 + 3", "1 2",   "5 @ 3", "10 / 0", "10 % 0",
      "2 ^ -1", "z + 1",  "min(1)", "abs()", "foo(1)", 0};
  Env env;
  int i;

  env_init(&env);
  env_set(&env, "x", 10);
  env_set(&env, "y", 3);

  printf("plain:\n");
  for (i = 0; plain_tab[i]; i++)
    run_expr(plain_tab[i], &env);
  printf("variables:\n");
  for (i = 0; var_tab[i]; i++)
    run_expr(var_tab[i], &env);
  printf("errors:\n");
  for (i = 0; bad_tab[i]; i++)
    run_expr(bad_tab[i], &env);
  printf("ok=%d bad=%d total=%d\n", n_ok, n_bad, n_ok + n_bad);
  return 0;
}
