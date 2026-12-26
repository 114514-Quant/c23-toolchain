// FEATURES: lang.decl.flex-array lang.expr.member lang.stmt.for
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>

struct Sum { int n; int d[]; };

int main(void) {
  struct Sum *s = malloc(sizeof(struct Sum) + 5 * sizeof(int));
  if (!s) return 1;
  s->n = 5;
  for (int i = 0; i < s->n; i++) s->d[i] = i * i;
  int total = 0;
  for (int i = 0; i < s->n; i++) total += s->d[i];
  printf("%d %d %d\n", s->n, s->d[4], total);
  free(s);
  return 0;
}
