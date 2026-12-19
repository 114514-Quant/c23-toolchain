// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>

typedef struct __attribute__((aligned(16))) { int i; } T;

T g[2];

int main(void) {
  unsigned long d = (unsigned long)(char *)&g[1] - (unsigned long)(char *)&g[0];
  printf("%lu\n", d);
  printf("%d\n", (int)((unsigned long)(char *)&g[0] % 16 == 0));
  return 0;
}
