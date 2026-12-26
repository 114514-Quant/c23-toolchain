// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.9p2: the equality operators require both operands to have
// arithmetic type, both to be pointers to compatible types, or one to be a
// pointer and the other a null pointer constant. A pointer compared against
// a floating value is none of these.
int main(void) {
  int x = 0;
  int *p = &x;
  return (p == 1.0) ? 1 : 0;
}
