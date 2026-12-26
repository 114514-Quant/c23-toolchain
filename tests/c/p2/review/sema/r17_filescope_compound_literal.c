// FEATURES: lang.init.compound-literal-storage lang.init.static-address
// MODE: run
// ORACLE: any
// C23 6.5.2.5p5: a file-scope compound literal has static storage duration, so it
// is a valid static initializer (GCC/clang accept; they print "1 2 6").
#include <stdio.h>
struct P { int x, y; };
static struct P p = (struct P){1, 2};
static const int *q = (int[]){5, 6};
int main(void) {
  printf("%d %d %d\n", p.x, p.y, q[1]);
  return 0;
}
