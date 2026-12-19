// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
int main(void) {
  const int c = 1;
  __asm__ ("" : "=r"(c));
  return 0;
}
