// FEATURES: lang.init.scalar lang.type.char-signed lang.func.definition
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 40;
  char c = 'A';
  short s = -1234;
  long l = 1234567890123L;
  unsigned u = 4000000000u;
  _Bool b = 5;
  _Bool b0 = 0;
  printf("%d %d %d %ld %u %d %d\n", a, c, s, l, u, b, b0);
  return 0;
}
