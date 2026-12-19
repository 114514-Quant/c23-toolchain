// FEATURES: lang.type.unsigned-wrap lang.init.scalar
static unsigned u1 = 0u - 1u;
static unsigned char uc1 = -1;
static unsigned long ul1 = -1ul;
static unsigned short us1 = 65536;
static unsigned short us2 = 65537;
static unsigned int u2 = 4000000000u + 4000000000u;
#include <stdio.h>
int main(void) {
  printf("%u %d %lu\n", u1, uc1, ul1);
  printf("%hu %hu %u\n", us1, us2, u2);
  printf("%d\n", uc1 + 1);
  return 0;
}
