// FEATURES: lang.init.empty-braces
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int a = {};
  double d = {};
  char c = {};
  printf("%d %d %d\n", a, (int)d, (int)c);
  return 0;
}
