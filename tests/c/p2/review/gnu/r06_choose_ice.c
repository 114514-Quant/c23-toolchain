// r06: __builtin_choose_expr / __builtin_choose_expr require an integer constant
// expression as the first argument.  GCC rejects a runtime condition
// ("first argument to '__builtin_choose_expr' must be an integer constant expression");
// c23cc currently accepts any condition (documented as a difference in doc/extensions.texi).
// MODE: compile-fail
// FEATURES: lang.gnu.builtins lang.expr.const-expr
int f(int x) {
  return __builtin_choose_expr(x, 1, 2);
}

int main(void) {
  return f(1);
}
