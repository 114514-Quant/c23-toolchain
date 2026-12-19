// FEATURES: lang.func.func-pointer-call lang.func.struct-arg lang.func.struct-ret lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
typedef struct { int x, y; } P;
static P padd(P a, P b) { P r = {a.x + b.x, a.y + b.y}; return r; }
static P (*pp)(P, P) = padd;
int main(void) {
  P a = {1, 2};
  P b = {10, 20};
  P c = pp(a, b);
  printf("%d %d\n", c.x, c.y);
  return 0;
}
