// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto objects are re-created (and re-initialised) on every iteration.
#include <stdio.h>
int main(void) {
  for (int i = 0; i < 3; i++) {
    auto int y = i * 2;
    printf("%d ", y);
  }
  printf("\n");
  return 0;
}

