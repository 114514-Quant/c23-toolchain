// FEATURES: lang.gnu.attribute lang.decl.attr-std
// MODE: run
// C23 [[gnu::...]] attribute syntax on declarations.
#include <stdio.h>

[[gnu::unused]] static int unused_g = 1;
[[gnu::aligned(8)]] static int aligned_g = 2;

int main(void) {
  printf("%d %d\n", unused_g, aligned_g);
  printf("%d\n", (int)(((unsigned long)&aligned_g & 7UL) == 0));
  return 0;
}
