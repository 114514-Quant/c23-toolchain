// FEATURES: lang.init.struct
// ORACLE: any
#include <stdio.h>
struct P { int x, y; };
static struct P gp = {7, 8};
int main(void) {
  struct P p = {1, 2};
  struct P q = {3};
  printf("%d %d %d %d %d\n", p.x, p.y, q.x, q.y, gp.y);
  return 0;
}
