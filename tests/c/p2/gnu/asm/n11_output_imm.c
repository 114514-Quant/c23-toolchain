// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
int main(void) {
  int x = 0;
  __asm__ ("" : "=i"(x));
  return 0;
}
