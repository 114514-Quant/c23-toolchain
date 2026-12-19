// FEATURES: lang.init.compound-literal
// ORACLE: any
#include <stdio.h>
int main(void) {
  int *a = (int[]){1, 2, 3};
  a[1] = 20;
  printf("%d %d\n", a[0] + a[1] + a[2], (int)sizeof((int[4]){0}));
  return 0;
}
