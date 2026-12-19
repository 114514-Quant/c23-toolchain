// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - one declaration per identifier per scope (no linkage)
void f(void) {
  int x;
  long x;
}
