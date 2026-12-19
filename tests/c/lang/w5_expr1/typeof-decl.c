// FEATURES: lang.decl.typeof
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 5;
  typeof(x) y = x * 2;        /* int */
  const typeof(x) z = 7;      /* const int */
  typeof_unqual(x) u = 1;     /* int, qualifiers removed */
  typeof(1L) big = 4000000000L;
  printf("%d %d %d %ld\n", y, z, u, (long)big);
  return 0;
}
