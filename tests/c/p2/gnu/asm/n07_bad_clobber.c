// MODE: compile-fail
// FEATURES: lang.gnu.asm-extended
int main(void) {
  int x = 0;
  __asm__ volatile ("" :: "r"(x) : "blorp");
  return 0;
}
