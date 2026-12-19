// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int A = 5;
int main(void) {
  constexpr int B = A * 3;
  int t[B] = {0};
  switch (1) { case B - 14: puts("one"); break; default: puts("other"); }
  printf("%d %zu\n", B, sizeof t / sizeof t[0]);
  return 0;
}
