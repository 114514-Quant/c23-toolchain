// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// a label list on plain extended asm (no goto qualifier) is rejected.
int f(void) {
  __asm__ ("" : : : : a);
  return 0;
a:
  return 1;
}
