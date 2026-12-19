// FEATURES: lang.debug.line-table
// CFLAGS: -g
#include <stdio.h>

int main(void) {
  int a[4] = {5, 6, 7, 8};
  int total = 0;
  for (int i = 0; i < 4; i++)
    total += a[i];
  printf("total=%d\n", total);
  return 0;
}
