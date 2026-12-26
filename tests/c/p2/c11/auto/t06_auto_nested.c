// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto objects in a loop body over an outer auto object.
#include <stdio.h>
int main(void) {
  auto int x = 3;
  for (int i = 0; i < 2; i++) {
    auto int y = x + i;
    printf("%d ", y);
  }
  printf("\n");
  return 0;
}

