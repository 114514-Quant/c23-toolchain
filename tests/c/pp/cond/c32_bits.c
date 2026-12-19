// FEATURES: pp.if-arith
#include <stdio.h>
int main(void) {
#if (0xF0 | 0x0F) == 0xFF && (0xF0 & 0x0F) == 0 && (0xF0 ^ 0x0F) == 0xFF && ~0 == -1
  printf("bits\n");
#endif
  return 0;
}
