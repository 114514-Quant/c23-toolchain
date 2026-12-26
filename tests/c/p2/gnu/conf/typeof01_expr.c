// FEATURES: lang.gnu.typeof lang.decl.typeof
// MODE: run
#include <stdio.h>

int main(void) {
  int i = 42;
  long l = 100000L;
  double d = 2.5;
  __typeof__(i) i2 = i + 1;
  __typeof__(l) l2 = l * 2;
  __typeof__(d) d2 = d;
  printf("%d %ld %d\n", i2, l2, (int)d2);
  printf("%zu %zu %zu\n", sizeof(__typeof__(i)), sizeof(__typeof__(l)), sizeof(__typeof__(d)));
  printf("%zu\n", sizeof(__typeof__(i + l)));
  printf("%zu\n", sizeof(__typeof__(i + d)));
  return 0;
}
