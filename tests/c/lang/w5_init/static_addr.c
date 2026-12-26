// FEATURES: lang.init.static-address
// ORACLE: any
#include <stdio.h>
int g = 5;
int garr[4] = {1, 2, 3, 4};
static int *p = &g;
static int *q = &garr[2];
static int *r = garr + 1;
int main(void) {
  printf("%d %d %d\n", *p, *q, *r);
  return 0;
}
