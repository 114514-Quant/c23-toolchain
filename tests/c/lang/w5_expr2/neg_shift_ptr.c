// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.7p2: each of the operands of the shift operators shall have
// integer type; a pointer is not.
int main(void) {
  int x = 0;
  int *p = &x;
  return (int)(p << 1);
}
