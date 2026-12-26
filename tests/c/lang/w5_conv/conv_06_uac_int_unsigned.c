// FEATURES: lang.type.uac
// MODE: run
// ORACLE: any
// 6.3.1.8: int + unsigned int converts to unsigned int
#include <stdio.h>
int main(void) {
  int i = -1;
  unsigned u = 1u;
  printf("%u\n", i + u);
  printf("%d\n", (int)_Generic(i + u, unsigned int: 1, int: 2, default: 0));
  printf("%d\n", i < u);
  printf("%u\n", 0u - 1u);
  printf("%d\n", -1 < 1u);
  return 0;
}
