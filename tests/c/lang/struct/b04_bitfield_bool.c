// FEATURES: lang.decl.bitfield lang.type.bool
// ORACLE: any
#include <stdio.h>
#include <stdbool.h>

struct BB { bool a : 1; bool b : 1; bool c : 1; };
struct BC { bool b : 1; char c; };

int main(void) {
  _Static_assert(sizeof(struct BB) == 1, "bb");
  _Static_assert(sizeof(struct BC) == 2, "bc");
  struct BB x;
  x.a = true;
  x.b = 5; /* converted to bool: nonzero -> true */
  x.c = 0;
  printf("%d %d %d %d\n", (int)x.a, (int)x.b, (int)x.c, (int)sizeof(struct BB));
  struct BC y;
  y.b = 1;
  y.c = 'k';
  printf("%d %c %d\n", (int)y.b, y.c, (int)sizeof(struct BC));
  return 0;
}
