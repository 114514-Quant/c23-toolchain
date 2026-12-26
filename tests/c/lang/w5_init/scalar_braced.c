// FEATURES: lang.init.scalar
// ORACLE: any
#include <stdio.h>
static int s = {42};
int main(void) {
  int x = {5};
  char c = {'z'};
  double d = {2};
  printf("%d %d %c %d\n", s, x, c, (int)d);
  return 0;
}
