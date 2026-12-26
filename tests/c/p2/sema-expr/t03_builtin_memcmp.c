// FEATURES: lang.gnu.builtins
// __builtin_memcmp maps to the library memcmp (sign compared, not printed)
#include <stdio.h>
int main(void) {
  char a[6] = "abcde", b[6] = "abcdf";
  int r1 = __builtin_memcmp(a, b, 5);
  int r2 = __builtin_memcmp(a, b, 4);
  int r3 = __builtin_memcmp(a, a, 5);
  printf("%d %d %d\n", r1 < 0, r2 == 0, r3 == 0);
  return 0;
}
