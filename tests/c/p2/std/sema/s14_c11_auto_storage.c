// FEATURES: lang.std.auto-storage lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// In C11 `auto` is only a storage class: `auto int x = 5;` is valid.
#include <stdio.h>
int main(void) {
  auto int x = 5;
  auto char c = 'A';
  printf("%d\n", x + c);
  return 0;
}
