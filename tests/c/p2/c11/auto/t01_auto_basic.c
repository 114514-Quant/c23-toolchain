// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto is only a storage-class specifier in C11 (C23 auto type inference
// does not exist).
#include <stdio.h>
int main(void) {
  auto int x = 5;
  auto char c = 'A';
  auto double d = 2.5;
  printf("%d %d %d\n", x, (int)c, (int)(d * 2));
  return 0;
}

