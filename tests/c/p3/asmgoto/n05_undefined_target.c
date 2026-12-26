// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// a goto target that is never declared in the function is rejected.
int f(void) {
  __asm__ goto ("jmp %l0" :: : : nowhere);
  return 0;
}
