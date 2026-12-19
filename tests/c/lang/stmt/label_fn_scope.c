// FEATURES: lang.stmt.goto lang.stmt.labels-c23
// MODE: run
#include <stdio.h>
/* a label's scope is the whole enclosing function, so a goto may jump
   into and out of any block in the same function */
static int cross_blocks(int n) {
  int hits = 0;
  if (n == 1)
    goto inside;
  {
    int local = 5;
    if (n == 2)
      goto outside;
    hits += local;
  }
inside:
  hits += 100;
outside:
  return hits;
}
int main(void) {
  printf("%d %d %d\n", cross_blocks(0), cross_blocks(1), cross_blocks(2));
  return 0;
}
