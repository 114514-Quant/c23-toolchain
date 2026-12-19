// FEATURES: lang.decl.bitfield lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
struct S { unsigned x : 3; };
int main(void) {
  struct S s;
  unsigned *p = &s.x; /* 6.5.3.2p3: & shall not be applied to a bit-field */
  return (int)(p != 0);
}
