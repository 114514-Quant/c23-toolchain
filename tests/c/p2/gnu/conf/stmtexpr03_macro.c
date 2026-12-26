// FEATURES: lang.gnu.stmt-expr
// MODE: run
#include <stdio.h>

#define MAX(a, b) ({ __typeof__(a) _a = (a); __typeof__(b) _b = (b); _a > _b ? _a : _b; })

int calls = 0;
static int side(int v) { calls++; return v; }

int main(void) {
  printf("%d\n", MAX(3, 9));
  printf("%d\n", MAX(12, 5));
  printf("%ld\n", MAX(7L, 3L));
  int r = MAX(side(4), side(6));
  printf("%d %d\n", r, calls);
  return 0;
}
