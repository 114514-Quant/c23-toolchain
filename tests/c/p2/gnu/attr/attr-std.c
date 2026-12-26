// FEATURES: lang.decl.attr-std lang.decl.attributes
// MODE: run
#include <stdio.h>
[[deprecated]] int old(void) { return 4; }
[[nodiscard]] int checked(void) { return 6; }
int main(void) {
  [[maybe_unused]] int unused_v = 0;
  int r = checked();
  (void)checked();
  printf("%d %d\n", old(), r);
  return 0;
}
