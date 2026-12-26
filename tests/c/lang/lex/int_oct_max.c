// FEATURES: lang.lex.int-oct lang.lex.int-type
// ORACLE: any
#include <stdio.h>
#define T(x) _Generic((x), int: 1, unsigned int: 2, long: 3, unsigned long: 4, long long: 5, unsigned long long: 6, default: 0)
int main(void) {
  printf("%lld %d\n", (long long)0777777777777777777777, T(0777777777777777777777));
  printf("%d %d\n", 0777777777777777777777 == 9223372036854775807, T(0777));
  return 0;
}
