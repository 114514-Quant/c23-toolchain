// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -O4
// ORACLE: none
// Pin (gcc 13 behavior): gcc 13 accepts -O4 (equivalent to -O3, exit 0); clang
// warns first, then treats it as -O3. c23cc now matches gcc: numeric levels
// above 3 are accepted and map to the highest implemented level (-O3).
#include <stdio.h>
int main(void) {
  printf("ok\n");
  return 0;
}
