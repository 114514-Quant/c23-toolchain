// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.6p2: for addition, either both operands shall have arithmetic type,
// or one operand shall be a pointer to an object type and the other shall
// have integer type. pointer + pointer is neither.
int main(void) {
  int a[2] = {0, 0};
  int *p = a, *q = a + 1;
  return (int)(p + q != a);
}
