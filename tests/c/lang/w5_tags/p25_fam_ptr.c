// FEATURES: lang.decl.flex-array lang.expr.member
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>

struct Vec { int len; int d[]; };

static struct Vec *make(int n) {
  struct Vec *v = malloc(sizeof(struct Vec) + (unsigned)n * sizeof(int));
  v->len = n;
  for (int i = 0; i < n; i++) v->d[i] = i * i;
  return v;
}

int main(void) {
  struct Vec *v = make(5);
  int sum = 0;
  for (int i = 0; i < v->len; i++) sum += v->d[i];
  printf("%d %d\n", v->len, sum);
  free(v);
  return 0;
}
