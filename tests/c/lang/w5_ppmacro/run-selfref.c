// FEATURES: pp.rescan
// MODE: run
// EXIT: 0
// Blue paint: the macro's own name inside its expansion refers to the
// object, it is not replaced again.
#include <stdio.h>
int A = 3;
#define A (A + 1)
int main(void) {
  printf("%d\n", A);
  return 0;
}
