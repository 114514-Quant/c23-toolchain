// FEATURES: lang.expr.call
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.2.2: the callee shall have pointer-to-function type */
  int x = 1;
  return x(2);
}
