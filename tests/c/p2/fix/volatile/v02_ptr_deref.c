// v02: dereferences of a pointer-to-volatile are volatile accesses: the store
// must not be forwarded to the loads and the two loads must not be merged.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
int main(void) {
  volatile int x = 7;
  volatile int *p = &x;
  *p = *p + 1;
  int a = *p;
  int b = *p;
  printf("%d %d %d\n", a, b, x);
  return 0;
}
// MODE: run
