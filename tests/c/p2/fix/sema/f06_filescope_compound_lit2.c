// FEATURES: lang.init.compound-literal-storage lang.init.static-address
// MODE: run
// ORACLE: any
// C23 6.5.2.5p5: file-scope compound literals have static storage duration and
// are valid static initializers of any pointer/aggregate object; GCC/clang
// print "1 2 5 6 7".
#include <stdio.h>
struct P { int x, y; };
static struct P p = (struct P){1, 2};
static const int *q = (int[]){5, 6, 7};
int main(void) {
  printf("%d %d %d %d %d\n", p.x, p.y, q[0], q[1], q[2]);
  return 0;
}
