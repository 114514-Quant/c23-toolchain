// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// asm goto without a label list is rejected.
int f(void) {
  __asm__ goto ("nop" : : : "memory");
  return 0;
}
