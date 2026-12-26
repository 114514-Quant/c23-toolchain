// FEATURES: lang.stmt.compound-scope lang.stmt.null
// MODE: run
#include <stdio.h>
int main(void) {
  /* empty compound statement */
  {}
  int x = 0;
  { x = 1; }
  { { { x += 1; } } }
  printf("x=%d\n", x);
  /* empty block as a loop body */
  int i = 0;
  for (i = 0; i < 3; i++) {
  }
  printf("i=%d\n", i);
  /* declarations at the start of a block, then statements */
  {
    int a = 2, b = 3;
    int s = a + b;
    printf("s=%d\n", s);
  }
  return 0;
}
