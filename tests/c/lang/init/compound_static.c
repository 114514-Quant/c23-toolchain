// FEATURES: lang.init.compound-literal-storage
// ORACLE: none
// C23 storage-class compound literals (clang 15 rejects; semantics per C23 6.7.10 / N3038)
#include <stdio.h>
int *tick(void) {
  static int *p = 0;
  int *q = (static int[]){0};
  if (!p) p = q;
  (*q)++;
  return p;
}
int main(void) {
  tick(); tick(); tick();
  printf("%d\n", *tick());
  return 0;
}
