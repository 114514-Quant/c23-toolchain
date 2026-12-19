// FEATURES: lang.expr.generic
// MODE: compile-fail
// ORACLE: any
int f(void) {
  /* C23 6.5.1.1: a void association requires a void controlling
     expression, but the controlling type here is int */
  return _Generic(1, void: 0, default: 1);
}
