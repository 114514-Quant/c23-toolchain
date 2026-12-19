// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  long v = 3;
  typeof(v) w = 4;
  int r = _Generic(w, long: 1, int: 2, default: 3);
  printf("%d %ld\n", r, (long)w);
  return 0;
}
