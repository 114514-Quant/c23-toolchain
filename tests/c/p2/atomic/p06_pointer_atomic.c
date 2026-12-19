// FEATURES: lang.atomic.qualifier
// MODE: run
// _Atomic(int *) pointer arithmetic and reads.
#include <stdio.h>
int main(void) {
  int a[5] = {0, 10, 20, 30, 40};
  _Atomic(int *) p = a;
  p += 2;
  printf("%d\n", *p);
  p++;
  printf("%d\n", *p);
  p--;
  printf("%d\n", *p);
  int *q = p + 2;
  printf("%d\n", *q);
  return 0;
}
