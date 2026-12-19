// FEATURES: pp.obj-macro pp.func-macro
// MODE: run
#include <stdio.h>
#define N 3
#define DOUBLE(x) ((x) * 2)
int a[N] = {1, 2, 3};
_Static_assert(DOUBLE(2) == 4, "ok");
int main(void) {
  printf("%d %d\n", (int)(sizeof(a) / sizeof(a[0])), DOUBLE(N));
  return 0;
}
