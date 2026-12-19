// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// DIAG: output operand 0 must use '&' constraint
// gcc 13: a "=t" output occupies st(0) before the inputs are read,
// so an input sharing that slot must use a matching-digit constraint
// ("output operand 0 must use '&' constraint").
int main(void) {
  double d = 1.0, e = 2.0;
  __asm__ ("" : "=t"(d) : "t"(e));
  return 0;
}
