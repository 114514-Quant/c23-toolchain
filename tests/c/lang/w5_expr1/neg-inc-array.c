// FEATURES: lang.expr.incdec
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.3.1: an array object is not a modifiable lvalue */
  int a[3];
  a++;
  return 0;
}
