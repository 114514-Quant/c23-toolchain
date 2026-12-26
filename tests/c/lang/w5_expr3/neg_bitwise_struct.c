// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.10p2: operands of & shall have integer type */
struct S { int x; };
int main(void) {
  struct S s1, s2;
  return (s1 & s2) ? 1 : 0;
}
