// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.5p2: each operand of the * operator shall have integer type; a
// pointer is not an integer.
int main(void) {
  int x = 1;
  int *p = &x;
  return (int)(p * 2);
}
