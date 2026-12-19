// FEATURES: lang.stmt.goto lang.stmt.compound-scope
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 0;
  goto in;
  x = 99; /* skipped */
  { in: x = 1; }
  printf("x=%d\n", x);
  return 0;
}
