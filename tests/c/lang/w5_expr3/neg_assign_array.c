// FEATURES: lang.diag.lvalue
// MODE: compile-fail
/* violates 6.5.16p2: the left operand of = must be a modifiable lvalue;
   an array is not (6.3.2.1p1) */
int main(void) {
  int a[3], b[3] = {1, 2, 3};
  a = b;
  return 0;
}
