// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.10p2: pointers are not integer types */
int main(void) {
  int *p, *q;
  return (p & q) ? 1 : 0;
}
