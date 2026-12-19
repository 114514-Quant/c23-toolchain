// FEATURES: lang.std.auto-storage lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// auto with an array declarator.
#include <stdio.h>
int main(void) {
  auto int a[3] = {1, 2, 3};
  int sum = 0;
  for (int i = 0; i < 3; i++) sum += a[i];
  printf("%d\n", sum);
  return 0;
}

