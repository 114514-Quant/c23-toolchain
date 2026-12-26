/* L3-DBG2-CG: enum types, enumerators with values, enum params. */
#include <stdio.h>
enum Color { RED, GREEN = 10, BLUE };
static enum Color pick(int n) { return n ? BLUE : RED; }
int main(void) {
  enum Color c = pick(1);
  int v = (int)c;
  printf("%d %d %d\n", v, (int)GREEN, c == BLUE);
  return 0;
}
/* EXPECT: 11 10 1 */
