// FEATURES: lang.decl.constexpr
// MODE: run
// ORACLE: gcc
#include <stdio.h>
constexpr int K = 42;
constexpr long L = 1000000000000L;
constexpr char C = 'A';
constexpr unsigned U = 4000000000u;
int arr[K - 40] = {7, 8};
int main(void) {
  constexpr int M = K * 2;
  printf("%d %ld %d %u %d %d\n", K, L, C, U, M, (int)(sizeof arr / sizeof arr[0]));
  printf("%d %d\n", arr[0], arr[1]);
  return 0;
}
