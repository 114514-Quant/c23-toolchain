// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// gcc 13: error: impossible constraint in 'asm' — "i" needs a constant;
// a runtime pointer is not a link-time address constant.
int g;
int main(void) {
  int *p = &g;
  __asm__ ("" : : "i"(p));
  return 0;
}
