// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((packed)) P { char a; int b; };

struct P g[3];

int main(void) {
  unsigned long d = (unsigned long)(char *)&g[1] - (unsigned long)(char *)&g[0];
  printf("%lu\n", d);
  g[1].a = 'x';
  g[1].b = 123456;
  printf("%c %d\n", g[1].a, g[1].b);
  return 0;
}
