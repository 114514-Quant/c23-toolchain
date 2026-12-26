// FEATURES: lang.lex.float-dec
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <stdint.h>
static void show(double d) {
  uint64_t b; memcpy(&b, &d, 8);
  printf("%016llx\n", (unsigned long long)b);
}
int main(void) {
  show(0.1);            /* 3fb999999999999a */
  show(1e23);           /* 44b52d02c7e14af6 */
  show(0.3);            /* 3fd3333333333333 */
  show(1e16 + 2.0);     /* 4341c37937e08001 */
  show(9007199254740993.0); /* rounds to even: 4340000000000000 */
  show(0.5);
  return 0;
}
