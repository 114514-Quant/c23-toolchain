// FEATURES: lang.lex.int-suffix
// ORACLE: host
#include <stdio.h>
int main(void) {
  unsigned long long v = 18446744073709551615ull;
  printf("%d\n", v == 18446744073709551615ull);
  printf("%d\n", (int)sizeof(v));
  long long big = 9007199254740993ll;
  printf("%d\n", (int)(big % 1000));
  return 0;
}
