// MODE: run
// FEATURES: lang.func.struct-ret lang.func.struct-arg
// Structs returned in memory (sret) flowing straight into calls that take structs by
// value, nested: the return slot of the inner call must not collide with the outgoing
// argument area of the outer call.
#include <stdio.h>
struct M { int n; long a[5][5]; };
static struct M mk(long v) {
  struct M r; r.n = 5;
  for (int i = 0; i < 5; i++) for (int j = 0; j < 5; j++) r.a[i][j] = v;
  return r;
}
static struct M mul(struct M x, struct M y) {
  struct M r; r.n = x.n;
  for (int i = 0; i < 5; i++) for (int j = 0; j < 5; j++) r.a[i][j] = x.a[i][j] * y.a[i][j];
  return r;
}
static long trace(struct M m) {
  long t = 0;
  for (int i = 0; i < m.n; i++) t += m.a[i][i];
  return t;
}
int main(void) {
  struct M p = mul(mk(2), mk(3));
  struct M q = mul(mul(mk(2), mk(3)), mk(4));
  printf("%ld %ld\n", trace(p), trace(q));
  return 0;
}
