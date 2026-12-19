// g08: the first argument of __builtin_choose_expr must be an integer constant
// expression; a runtime condition is rejected (GCC: "first argument to
// '__builtin_choose_expr' not a constant").  c23cc's old lowering to a conditional
// expression accepted any condition.
// MODE: compile-fail
// FEATURES: lang.gnu.builtins lang.expr.const-expr
static int side;
int nonconst(void) { return side; }
int main(void) {
  return __builtin_choose_expr(nonconst(), 1, 2);
}
