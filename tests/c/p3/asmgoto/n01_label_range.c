// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// a numeric %l reference beyond the label list is rejected.
int f(int x) {
  __asm__ goto ("jmp %l3" : : "r"(x) : : a, b);
  return 0;
a:
  return 1;
b:
  return 2;
}
