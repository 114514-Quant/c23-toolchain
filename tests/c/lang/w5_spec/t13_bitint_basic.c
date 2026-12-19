// FEATURES: lang.type.bitint
// _BitInt(7): signed bit-precise integer, in-range arithmetic
#include <stdio.h>
int main(void) {
  _BitInt(7) a = 40wb;
  _BitInt(7) b = -30wb;
  _BitInt(7) c = a + b;
  printf("%d\n", (int)c);
  printf("%d\n", (int)(a - 10wb));
  printf("%d\n", (int)(a / 2wb));
  printf("%d\n", (int)sizeof(_BitInt(7)));
  return 0;
}
