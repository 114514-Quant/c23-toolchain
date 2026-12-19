// FEATURES: lang.type.float-arith lang.type.nan-inf
// MODE: run
// overflow to infinity and underflow to zero in float arithmetic
#include <stdio.h>
#include <float.h>

int main(void) {
  float big = 3.0e38f;
  printf("%d\n", (int)(big * 10.0f > FLT_MAX));             /* +inf */
  printf("%d\n", (int)(big * 10.0f == big * 10.0f));        /* inf == inf */
  printf("%d\n", (int)(-big * 10.0f < -FLT_MAX));           /* -inf */
  printf("%d\n", (int)(big * 10.0f - big * 10.0f != 1.0f)); /* inf - inf = NaN */
  float tiny = FLT_MIN;                                     /* 2^-126, smallest normal */
  printf("%d\n", tiny > 0.0f);
  printf("%d\n", (int)(tiny * 2.0f > tiny));
  printf("%d\n", (int)(tiny / 4.0f > 0.0f && tiny / 4.0f < tiny)); /* subnormal */
  float denorm = tiny / 4.0f;
  printf("%d\n", (int)(denorm / 4.0f > 0.0f));              /* still subnormal */
  float u = 1.0e-45f;                                       /* smallest subnormal region */
  printf("%d\n", (int)(u / 4.0f == 0.0f));                  /* underflow to 0 */
  printf("%d\n", (int)(1.0f / big > 0.0f));
  printf("%d\n", (int)(big * big == big * 10.0f));          /* both +inf */
  return 0;
}
