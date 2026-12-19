// FEATURES: lang.decl.anon-member lang.init.struct lang.init.brace-elision
// ORACLE: any
#include <stdio.h>

struct P { int x; int y; };
struct Q { int tag; union { struct P p; long l; }; };

int main(void) {
  struct Q q = { 1, { 7, 8 } };   /* initializes q.p through the anonymous union */
  printf("%d %d %d\n", q.tag, q.p.x, q.p.y);
  struct Q r = { 2, { 42, 0 } };
  printf("%d %d\n", r.tag, r.p.x);
  return 0;
}
