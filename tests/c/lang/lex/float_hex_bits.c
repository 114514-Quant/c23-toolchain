// FEATURES: lang.lex.float-hex
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <stdint.h>
static void show(double d) {
  uint64_t b; memcpy(&b, &d, 8);
  printf("%016llx\n", (unsigned long long)b);
}
int main(void) {
  show(0x1p-1074);              /* 0000000000000001 */
  show(0x1p52);                 /* 4330000000000000 */
  show(0x1.fffffffffffffp1023); /* 7fefffffffffffff */
  show(0x1.5p3);                /* 402a000000000000 */
  printf("%d %d\n", 0x1p-1074 > 0.0, 0x1p-1074 < 1e-300);
  return 0;
}
