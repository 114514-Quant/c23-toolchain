// MODE: run
// FEATURES: lang.expr.sizeof-vla lang.decl.vla
// The runtime size of a VLA stays live across the alloca (whose lowering rounds the size
// up in place) and across calls, and `sizeof` still yields the un-rounded byte size.
#include <stdio.h>
static long id(long x) { return x; }
int main(void) {
  int n = 5;
  int a[n * 2];
  long sz = (long)sizeof a;
  long before = id(1);
  long after = id(2);
  printf("%ld %ld %ld\n", sz, before, after);
  return 0;
}
