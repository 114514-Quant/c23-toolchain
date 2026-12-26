// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
int main(void) {
  int x = 1, y = 0;
  __asm__ ("" : "=r"(y) : "i"(x));
  return 0;
}
