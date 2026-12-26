// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.5p2: each operand of the % operator shall have integer type.
int main(void) {
  return 3.5 % 2;
}
