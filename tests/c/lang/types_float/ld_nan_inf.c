// FEATURES: lang.type.long-double lang.type.nan-inf
// MODE: run
// NaN and infinity in long double
#include <stdio.h>

int main(void) {
  long double nan = __builtin_nanl("");
  long double inf = __builtin_infl();
  printf("%d\n", nan != nan);
  printf("%d\n", nan == nan);
  printf("%d\n", nan < 1.0L);
  printf("%d\n", nan > 1.0L);
  printf("%d\n", inf > 1e300L);
  printf("%d\n", -inf < 0.0L);
  printf("%d\n", (int)(inf + 1.0L == inf));
  printf("%d\n", (int)(1.0L / inf == 0.0L));
  printf("%d\n", (int)(inf - inf != inf)); /* NaN */
  long double x = nan + 1.0L;
  printf("%d\n", x != x);
  return 0;
}
