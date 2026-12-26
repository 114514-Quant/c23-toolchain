// FEATURES: lang.type.int-sizes
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
char c = 'A';
signed char sc = -5;
unsigned char uc = 250;
short sh = -1000;
int main(void) {
  c += 2; sc -= 1; uc += 10; sh *= -2;
  printf("%c %d %u %d\n", c, sc, uc, sh);
  return 0;
}
