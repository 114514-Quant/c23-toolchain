// FEATURES: lang.decl.flex-array lang.expr.member lang.stmt.for
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>

struct Buf { int n; char d[]; };

int main(void) {
  struct Buf *b = malloc(sizeof(struct Buf) + 4);
  if (!b) return 1;
  b->n = 4;
  b->d[0] = 'a';
  b->d[1] = 'b';
  b->d[2] = 'c';
  b->d[3] = 'd';
  for (int i = 0; i < b->n; i++) putchar(b->d[i]);
  putchar('\n');
  free(b);
  return 0;
}
