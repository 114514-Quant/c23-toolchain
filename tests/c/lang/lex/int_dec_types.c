// FEATURES: lang.lex.int-dec lang.lex.int-type
// ORACLE: any
#include <stdio.h>
#define T(x) _Generic((x), int: 1, unsigned int: 2, long: 3, unsigned long: 4, long long: 5, unsigned long long: 6, default: 0)
int main(void) {
  printf("%d %d %d\n", T(1), T(10), T(2147483647));
  printf("%d %d %d\n", T(2147483648), T(4294967295), T(4294967296));
  printf("%d %d\n", T(9223372036854775807), T(1000000000000000000));
  return 0;
}
