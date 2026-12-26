// FEATURES: lang.type.float-conv
// MODE: run
// float -> double widening is exact
#include <stdio.h>

int main(void) {
  printf("%d\n", (int)((double)0.5f == 0.5));
  printf("%d\n", (int)((double)0.25f == 0.25));
  printf("%d\n", (int)((double)2.75f == 2.75));
  printf("%d\n", (int)((double)0.1f > 0.1));   /* 0.1f = 0.100000001490116... */
  printf("%d\n", (int)((double)0.2f > 0.2));
  printf("%d\n", (int)((double)0.7f < 0.7));   /* 0.7f = 0.699999988079071... */
  printf("%d\n", (int)((double)(1.0f / 3.0f) == 1.0f / 3.0f));
  printf("%lld\n", (long long)((double)(1.0f / 3.0f) * 1.0e9)); /* 333333343 */
  printf("%lld\n", (long long)(1.0 / 3.0 * 1.0e9));             /* 333333333 */
  printf("%d\n", (int)((double)16777216.0f == 16777216.0));
  printf("%d\n", (int)((double)16777217.0f == 16777216.0));     /* rounds at 2^24 */
  return 0;
}
