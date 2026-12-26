// FEATURES: lang.stmt.compound-scope lang.decl.static-local
// MODE: run
#include <stdio.h>
static int counter(void) {
  static int n = 0;
  n++;
  return n;
}
int main(void) {
  /* a block-scope static keeps its value across iterations */
  for (int i = 0; i < 3; i++) {
    static int s = 10;
    s += i;
    printf("s=%d ", s);
  }
  printf("\n");
  int a = counter();
  int b = counter();
  int c = counter();
  printf("%d %d %d\n", a, b, c);
  /* static in an inner block is distinct from the outer one */
  {
    static int s = 5;
    printf("inner s=%d\n", s);
  }
  return 0;
}
