// FEATURES: lang.decl.constexpr
// C23 constexpr objects at file and block scope (C23 6.7.1); needs a C23 oracle
#include <stdio.h>
constexpr int k = 5;
constexpr int n = k * 2;
int arr[n];
int main(void) {
  constexpr int m = k + 1;
  printf("%d %d %d %d\n", k, n, (int)(sizeof arr / sizeof *arr), m);
  return 0;
}
