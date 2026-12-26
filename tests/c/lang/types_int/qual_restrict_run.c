// FEATURES: lang.type.qualifiers
// MODE: run
#include <stdio.h>
static void copy(int *restrict dst, const int *restrict src, unsigned n) {
  for (unsigned i = 0; i < n; i++)
    dst[i] = src[i];
}
int main(void) {
  int a[5] = {1, 2, 3, 4, 5};
  int b[5] = {0};
  copy(b, a, 5);
  printf("%d %d %d %d %d\n", b[0], b[1], b[2], b[3], b[4]);
  return 0;
}
