// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
int main(void) {
  int x = 0;
  __asm__ ("" : "=r"(x) : "=r"(5));
  return 0;
}
