// MODE: run
// FEATURES: lang.type.qualifiers
// C23 6.7.4: restrict-qualified parameters
#include <stdio.h>
void copy(int *restrict dst, const int *restrict src, int n) {
  for (int i = 0; i < n; i++) dst[i] = src[i];
}
int main(void) {
  int a[4] = { 1, 2, 3, 4 };
  int b[4] = { 0, 0, 0, 0 };
  copy(b, a, 4);
  printf("%d%d%d%d\n", b[0], b[1], b[2], b[3]);
  return 0;
}
