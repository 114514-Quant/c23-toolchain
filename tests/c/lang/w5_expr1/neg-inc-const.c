// FEATURES: lang.expr.incdec
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.3.1: the operand of ++ shall be a modifiable lvalue;
     a const-qualified object is not modifiable */
  const int c = 1;
  c++;
  return 0;
}
