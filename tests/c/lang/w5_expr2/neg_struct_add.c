// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.6p2: addition requires arithmetic operands or a pointer plus an
// integer; a struct is neither.
struct S { int a; };
int main(void) {
  struct S s = {1};
  return (int)(s + 1 == s);
}
