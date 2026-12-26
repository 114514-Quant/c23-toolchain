// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
// ORACLE: none
// a %l[name] reference to a label that is not in the list is rejected.
int f(int x) {
  __asm__ goto ("jmp %l[nope]" :: : : a);
  return 0;
a:
  return 1;
}
