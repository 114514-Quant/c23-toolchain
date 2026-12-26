// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto objects in inner blocks go out of scope at the closing brace.
#include <stdio.h>
int main(void) {
  auto int x = 1;
  {
    auto int x = 2;
    printf("%d\n", x);
  }
  {
    auto int y = 9;
    printf("%d\n", y + x);
  }
  return 0;
}

