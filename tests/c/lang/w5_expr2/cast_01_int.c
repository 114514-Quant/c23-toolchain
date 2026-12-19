// FEATURES: lang.expr.cast lang.type.int-conv
// ORACLE: any
#include <stdio.h>
#include <limits.h>
int main(void) {
  /* conversions to unsigned types are modulo 2^N (C23 6.3.1.3p2) */
  printf("%d\n", (unsigned char)-1);
  printf("%d\n", (unsigned short)-3);
  printf("%u\n", (unsigned int)-7);
  /* in-range signed conversions keep the value */
  printf("%d\n", (int)123456L);
  printf("%d\n", (signed char)100);
  printf("%d\n", (short)300);
  printf("%ld\n", (long)(int)-5);
  /* cast binds tighter than binary operators */
  printf("%d\n", (int)2 + 3);
  printf("%d\n", (int)(2 + 3.5));
  /* INT_MIN survives the round trip through unsigned */
  unsigned int u = (unsigned int)INT_MIN;
  printf("%d\n", (int)u);
  return 0;
}
