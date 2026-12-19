// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  const int ci = 5;
  typeof(ci) x = 6; /* typeof preserves qualifiers: x is const int */
  printf("%d %d\n", ci, x);
  return 0;
}
