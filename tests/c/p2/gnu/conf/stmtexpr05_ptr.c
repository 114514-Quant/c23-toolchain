// FEATURES: lang.gnu.stmt-expr
// MODE: run
#include <stdio.h>

static int table[5] = { 10, 20, 30, 40, 50 };

int main(void) {
  int *p = ({
    int *q = table;
    q += 2;
    q;
  });
  printf("%d\n", *p);
  printf("%d\n", ({ int s = 0; int *e = table + 5; for (int *t = table; t < e; t++) s += *t; s; }));
  printf("%zu\n", sizeof(({ table; })));
  return 0;
}
