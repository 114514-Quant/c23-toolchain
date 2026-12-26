// FEATURES: lang.decl.constexpr
// Chained constexpr initializers (C23 6.7.1); needs a C23 oracle
#include <stdio.h>
constexpr int a = 3;
constexpr int b = a * a;
constexpr int c = b + a;
constexpr int d = c * 10;
int arr[d];
int main(void) {
  constexpr int e = d / 4;
  printf("%d %d %d %d %d\n", a, b, c, (int)(sizeof arr / sizeof *arr), e);
  return 0;
}
