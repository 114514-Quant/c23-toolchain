// FEATURES: lang.type.uac
// MODE: run
// ORACLE: any
// 6.3.1.8: long can represent all unsigned int values, so long wins
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)_Generic(1L + 1u, long: 1, unsigned int: 2, unsigned long: 3, default: 0));
  printf("%d\n", (int)_Generic(1u + 1ul, unsigned long: 1, long: 2, default: 0));
  printf("%d\n", (int)_Generic(1 + 1l, long: 1, default: 0));
  printf("%d\n", (int)_Generic(1 + 1u, unsigned int: 1, int: 2, default: 0));
  printf("%lu\n", 4294967295u + 1L);
  return 0;
}
