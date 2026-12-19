// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.3.2: the operand of unary * shall be a pointer */
  int x = 1;
  return *x;
}
