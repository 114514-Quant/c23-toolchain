// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.6p3: for subtraction, both operands shall have arithmetic type,
// both be pointers to compatible object types, or the left operand shall be a
// pointer and the right an integer. integer - pointer is none of these.
int main(void) {
  int a[2] = {0, 0};
  int *p = a;
  return (int)(3 - p != (int *)0);
}
