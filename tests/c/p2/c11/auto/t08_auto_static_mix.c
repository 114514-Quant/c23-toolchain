// FEATURES: lang.std.auto-storage lang.decl.static-local lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto (fresh each call) next to static (persists across calls).
#include <stdio.h>
int main(void) {
  for (int i = 0; i < 2; i++) {
    auto int a = 0;
    static int s = 0;
    a++; s++;
    printf("%d %d\n", a, s);
  }
  return 0;
}

