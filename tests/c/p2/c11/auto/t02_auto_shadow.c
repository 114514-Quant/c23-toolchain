// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto objects in nested blocks shadow outer ones like any other local.
#include <stdio.h>
int main(void) {
  auto int x = 1;
  {
    auto int x = 2;
    printf("%d\n", x);
  }
  printf("%d\n", x);
  return 0;
}

