// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

/* Initialized declarations on separate lines each get their own line row. */
int main(void) {
  int a = 10, b = 32;
  int c = a + b;
  int d = c * 2;
  char s[] = "ok";
  printf("%d %d %s\n", c, d, s);
  return 0;
}
