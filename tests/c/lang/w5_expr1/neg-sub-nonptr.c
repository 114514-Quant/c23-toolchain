// FEATURES: lang.expr.subscript
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.2.1: one operand shall have pointer type and the other
     integer type; here both are int */
  int x = 1, y = 2;
  return 1[x] + y;
}
