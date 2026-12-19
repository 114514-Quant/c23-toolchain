// FEATURES: lang.gnu.asm-constraints
// MODE: compile-fail
int main(void) {
  int x = 1, y = 0;
  __asm__ ("movl %1, %0" : "=r"(y) : "1"(x));
  return 0;
}
