// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
int main(void) {
  int x = 0;
  __asm__ ("addl %1, %0" : "+r"(x) : "I"(64));
  return 0;
}
