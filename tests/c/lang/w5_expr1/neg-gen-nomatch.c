// FEATURES: lang.expr.generic
// MODE: compile-fail
// ORACLE: any
int f(void) {
  /* C23 6.5.1.1: without a default association the controlling type
     (int) shall be compatible with exactly one association */
  return _Generic(1, double: 1, char: 2);
}
