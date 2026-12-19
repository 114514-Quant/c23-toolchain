// FEATURES: lang.atomic.qualifier
// MODE: run
// _Atomic-qualified lvalues: plain assignment, compound assignment, ++/--.
#include <stdio.h>
int main(void) {
  _Atomic int x = 0;
  x = 5;
  x += 3;
  x++;
  int before = x;
  int post = x--;   /* separate statements: x and x-- in one argument list is unsequenced */
  printf("%d %d\n", before, post);
  printf("%d\n", x);
  return 0;
}
