// FEATURES: lang.type.bool lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Bool is a keyword in C11; conversions to _Bool map 0 to 0 and every
// other value to 1.
#include <stdio.h>
int main(void) {
  _Bool b = 1;
  _Bool arr[3] = {0, 1, 2};
  int n = 0;
  for (int i = 0; i < 3; i++) n += arr[i];
  printf("%d %d %d\n", (int)sizeof(_Bool), (int)b, n);
  return 0;
}

