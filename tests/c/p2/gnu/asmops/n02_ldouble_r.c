// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// gcc 13 rejects long double under a general-register constraint.
int main(void) {
  long double x = 2.0L;
  __asm__ ("" : "=r"(x));
  return 0;
}
