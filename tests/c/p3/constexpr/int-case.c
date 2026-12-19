// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr int LO = 1;
constexpr int HI = 9;
int classify(int x) {
  switch (x) {
    case LO: return 10;
    case HI: return 90;
    default: return -1;
  }
}
int main(void) {
  printf("%d %d %d\n", classify(1), classify(9), classify(5));
  return 0;
}
