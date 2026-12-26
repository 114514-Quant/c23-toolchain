// MODE: run
// FEATURES: lang.type.qualifiers
// C23 6.7.3p7: volatile objects are read and written as written
#include <stdio.h>
int main(void) {
  volatile int v = 0;
  int sum = 0;
  for (int i = 0; i < 3; i++) { v = v + 2; sum += v; }
  printf("%d\n", sum);
  printf("%d\n", v);
  return 0;
}
