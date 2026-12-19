// FEATURES: lang.type.bool
// MODE: run
// ORACLE: any
// C23 6.3.1.1p2: bool promotes to int in arithmetic
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool a = true, b = false;
  printf("%d\n", a + b);
  printf("%d\n", a + a);
  printf("%d\n", (bool)3);
  printf("%d\n", a == b);
  printf("%d\n", a > b);
  bool c = 2;
  printf("%d\n", c);
  return 0;
}
