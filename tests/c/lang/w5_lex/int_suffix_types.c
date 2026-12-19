// FEATURES: lang.lex.int-suffix
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(1u));
  printf("%d\n", (int)sizeof(1U));
  printf("%d\n", (int)sizeof(1l));
  printf("%d\n", (int)sizeof(1L));
  printf("%d\n", (int)sizeof(1ul));
  printf("%d\n", (int)sizeof(1lu));
  printf("%d\n", (int)sizeof(1ll));
  printf("%d\n", (int)sizeof(1ull));
  return 0;
}
