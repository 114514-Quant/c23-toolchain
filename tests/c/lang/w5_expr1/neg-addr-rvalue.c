// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
int main(void) {
  /* C23 6.5.3.2: the operand of unary & shall be a function designator,
     the result of [] or unary *, or an lvalue designating an object */
  int *p = &5;
  return p != 0;
}
