// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int A[4] = { 10, 20, 30, 40 };
int main(void) {
  int s = 0;
  for (int i = 0; i < 4; i++) s += A[i];
  printf("%d %d %d\n", A[0], A[3], s);
  return 0;
}
