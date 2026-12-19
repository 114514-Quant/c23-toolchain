// FEATURES: lang.expr.member
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.2.3: the operand of '.' shall have structure or union type */
  int x = 1;
  return x.a;
}
