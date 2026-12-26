// MODE: compile-fail
// FEATURES: lang.gnu.asm-constraints
int main(void) {
  int x = 1;
  __asm__ ("" :: "m"(x + 2));
  return 0;
}
