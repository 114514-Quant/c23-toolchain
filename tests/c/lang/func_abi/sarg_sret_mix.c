// FEATURES: lang.func.struct-arg lang.func.struct-ret lang.func.float-args lang.decl.struct
// ORACLE: any
#include <stdio.h>
typedef struct { int i; double d; } ID;
typedef struct { long a, b, c; } L3;
static ID mix_all(int pre, ID x, double mid, L3 big, ID y, int post) {
  ID r = {pre + x.i + y.i + post, x.d + y.d + mid};
  return r;
}
int main(void) {
  ID x = {1, 1.5};
  ID y = {2, 2.5};
  L3 big = {10, 20, 30};
  ID r = mix_all(100, x, 0.25, big, y, 200);
  printf("%d %d\n", r.i, (int)(r.d * 4));
  return 0;
}
