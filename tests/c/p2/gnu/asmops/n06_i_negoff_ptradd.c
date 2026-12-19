// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
// ORACLE: none
// "i" needs a constant expression; a local object has no
// link-time address.
int main(void) {
  int loc = 1;
  __asm__ ("" : : "i"(&loc));
  return 0;
}
