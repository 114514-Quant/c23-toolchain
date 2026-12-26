// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.13p2: operands of && shall have scalar type */
struct S { int x; };
int main(void) {
  struct S s;
  return (s && 1) ? 1 : 0;
}
