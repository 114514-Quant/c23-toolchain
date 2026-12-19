// FEATURES: lang.link.init-array lang.expr.addr-deref
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int data[4] = { 1, 2, 3, 4 };
int *gp = &data[2];
int main(void) {
  printf("%d\n", *gp);
  *gp = 30;
  printf("%d %d\n", data[2], (int)(gp - data));
  return 0;
}
