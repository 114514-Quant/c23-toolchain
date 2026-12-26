// FEATURES: lang.type.nan-inf
// MODE: run
// NaN: comparisons are always false, NaN != NaN
#include <stdio.h>

int main(void) {
  double nan = __builtin_nan("");
  printf("%d\n", nan != nan);
  printf("%d\n", nan == nan);
  printf("%d\n", nan < 1.0);
  printf("%d\n", nan > 1.0);
  printf("%d\n", nan <= 1.0);
  printf("%d\n", nan >= 1.0);
  printf("%d\n", nan == 1.0);
  printf("%d\n", nan != 1.0);
  printf("%d\n", !(nan < 1.0));
  printf("%d\n", 1.0 < nan);
  printf("%d\n", 1.0 > nan);
  return 0;
}
