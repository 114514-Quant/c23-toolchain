// FEATURES: lang.init.compound-literal lang.func.struct-arg
// ORACLE: any
#include <stdio.h>
struct Pt { int x, y; };
int sum(struct Pt p) { return p.x + p.y; }
int main(void) {
  printf("%d\n", sum((struct Pt){3, 4}));
  printf("%d\n", sum((struct Pt){.x = 10, .y = 1}));
  return 0;
}
