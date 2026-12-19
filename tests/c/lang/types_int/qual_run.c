// FEATURES: lang.type.qualifiers
// MODE: run
#include <stdio.h>
int main(void) {
  const int ci = 42;
  volatile int vi = 7;
  const volatile int cvi = 9;
  int x = 5;
  const int *p = &x;
  printf("%d %d %d %d\n", ci, vi, cvi, *p);
  int y = 10;
  int *restrict r1 = &y;
  *r1 = 11;
  printf("%d\n", r1 == &y ? *r1 : -1);
  return 0;
}
