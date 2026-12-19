// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.7p2: each of the operands of the shift operators shall have
// integer type.
int main(void) {
  return (int)(1.0 << 2);
}
