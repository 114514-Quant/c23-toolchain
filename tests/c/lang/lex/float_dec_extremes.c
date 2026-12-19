// FEATURES: lang.lex.float-dec
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <float.h>
static void show(double d) {
  uint64_t b; memcpy(&b, &d, 8);
  printf("%016llx\n", (unsigned long long)b);
}
int main(void) {
  show(1.7976931348623157e308);  /* DBL_MAX: 7fefffffffffffff */
  show(2.2250738585072014e-308); /* DBL_MIN: 0010000000000000 */
  show(5e-324);                  /* DBL_TRUE_MIN: 0000000000000001 */
  printf("%d %d %d\n", DBL_MAX == 1.7976931348623157e308, DBL_MIN == 2.2250738585072014e-308, DBL_EPSILON == 2.220446049250313e-16);
  printf("%d %d\n", 5e-324 > 0.0, 5e-324 < 1e-300);
  return 0;
}
