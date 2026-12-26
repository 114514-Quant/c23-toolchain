// FEATURES: lang.decl.auto
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  const int ci = 5;
  auto x = ci; /* auto drops top-level qualifiers: x is int */
  x = 6;
  printf("%d %d\n", ci, x);
  return 0;
}
