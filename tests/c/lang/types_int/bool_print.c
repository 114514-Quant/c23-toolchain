// FEATURES: lang.type.bool
// MODE: run
#include <stdbool.h>
#include <stdio.h>
int main(void) {
  bool b0 = 0, b1 = 3, b2 = -1, b3 = 255;
  printf("%d %d %d %d\n", (int)b0, (int)b1, (int)b2, (int)b3);
  printf("%d\n", !0);
  printf("%d\n", !5);
  printf("%d\n", true + true);
  printf("%d\n", (int)(bool)(1 < 2));
  printf("%d\n", (int)(bool)(void *)0);
  printf("%d\n", (int)(bool)"x");
  return 0;
}
