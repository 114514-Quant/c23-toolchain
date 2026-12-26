// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// gcc 13 rejects an integer operand under the x87 constraint u.
int main(void) {
  double d = 0.0;
  int n = 0;
  __asm__ ("" : "+t"(d) : "u"(n));
  return 0;
}
