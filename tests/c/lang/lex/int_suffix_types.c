// FEATURES: lang.lex.int-suffix lang.lex.int-type
// ORACLE: any
#include <stdio.h>
#define T(x) _Generic((x), int: 1, unsigned int: 2, long: 3, unsigned long: 4, long long: 5, unsigned long long: 6, default: 0)
int main(void) {
  printf("%d %d %d %d\n", T(1u), T(1U), T(1l), T(1L));
  printf("%d %d %d %d\n", T(1ll), T(1LL), T(1ul), T(1LU));
  printf("%d %d %d %d\n", T(1ull), T(1LLU), T(1llu), T(1uLL));
  return 0;
}
