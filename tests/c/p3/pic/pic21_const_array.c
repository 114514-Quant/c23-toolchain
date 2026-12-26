// FEATURES: lang.type.qualifiers lang.init.array
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
const int limits[5] = { 10, 20, 30, 40, 50 };
int idx = 3;
int main(void) {
  int v = 0;
  for (int i = 0; i <= idx; i++) v += limits[i];
  printf("%d %d\n", v, limits[4]);
  return 0;
}
