// FEATURES: lang.prog.data-structures
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int a1 = 1, a2 = 2, a3 = 3, a4 = 4, a5 = 5, a6 = 6, a7 = 7, a8 = 8;
static int s1 = 10, s2 = 20, s3 = 30, s4 = 40;
int main(void) {
  int sum = a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8;
  int ssum = s1 + s2 + s3 + s4;
  a4 = s2;
  s4 = a8;
  printf("%d %d %d %d\n", sum, ssum, a4, s4);
  return 0;
}
