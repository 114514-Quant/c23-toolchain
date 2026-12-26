// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// the same label twice in the label list is rejected.
int f(int x) {
  __asm__ goto ("jmp %l0" :: : : a, a);
  return 0;
a:
  return 1;
}
