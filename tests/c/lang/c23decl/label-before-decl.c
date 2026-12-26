// FEATURES: lang.stmt.labels-c23
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int n = 0;
  goto skip;
first:
  n += 1;
skip:
  int m = 5; /* declaration after label: C23 */
  printf("%d %d\n", n, m);
  return 0;
}
