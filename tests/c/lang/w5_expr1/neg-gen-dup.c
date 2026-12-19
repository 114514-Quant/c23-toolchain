// FEATURES: lang.expr.generic
// MODE: compile-fail
// ORACLE: any
int f(void) {
  /* C23 6.5.1.1: no two generic associations shall be compatible
     (int appears twice) */
  return _Generic(1, int: 1, long: 2, int: 3);
}
