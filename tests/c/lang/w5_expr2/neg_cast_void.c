// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.4p2: the operand of a cast to a non-void type shall have scalar
// type; a void expression is not scalar.
void f(void) { return; }
int main(void) {
  int x = (int)f();
  return x;
}
