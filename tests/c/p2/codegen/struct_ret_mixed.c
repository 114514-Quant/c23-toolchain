// MODE: run
// FEATURES: lang.func.struct-ret lang.func.struct-arg lang.func.many-args
// Memory-class struct returns interleaved with register-class scalar arguments and
// results: the hidden return pointer must not collide with argument registers.
#include <stdio.h>
struct P { long x, y; };
static struct P mk(long x, long y) { struct P p = { x, y }; return p; }
static struct P add(struct P a, struct P b, long k) {
  struct P r = { a.x + b.x + k, a.y + b.y - k };
  return r;
}
static long dot(struct P a, struct P b) { return a.x * b.x + a.y * b.y; }
int main(void) {
  struct P s = add(mk(1, 2), mk(3, 4), 10);
  printf("%ld %ld %ld\n", s.x, s.y, dot(s, mk(2, 3)));
  return 0;
}
