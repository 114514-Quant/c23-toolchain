// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int V = 100;
int main(void) {
  printf("%d\n", V);
  {
    constexpr int V = 2;
    printf("%d\n", V);
  }
  printf("%d\n", V);
  return 0;
}
