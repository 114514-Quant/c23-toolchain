// FEATURES: lang.diag.redecl
// ORACLE: gcc
// An inner block may redeclare a parameter name.
#include <stdio.h>
int f(int a) {
  int outer = a;
  {
    int a = 100;
    outer += a;
  }
  return outer + a;
}
int main(void) {
  printf("%d\n", f(5));
  return 0;
}
