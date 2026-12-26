// FEATURES: lang.type.compat
// MODE: run
// 6.2.6.1p5 - same object representation; a memcpy copy preserves the value
#include <stdio.h>
#include <string.h>
struct pair { int a; int b; };
int main(void) {
  struct pair x = {11, 22};
  struct pair y;
  memcpy(&y, &x, sizeof y);
  int eq = memcmp(&x, &y, sizeof x) == 0;
  printf("%d %d %d\n", y.a, y.b, eq);
  return (y.a == 11 && y.b == 22) ? 0 : 1;
}
