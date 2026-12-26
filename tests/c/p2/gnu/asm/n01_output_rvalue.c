// FEATURES: lang.gnu.asm-extended
// MODE: compile-fail
int main(void) {
  int x = 0;
  __asm__ ("" : "=r"(x + 1));
  return 0;
}
