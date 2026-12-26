// FEATURES: lang.func.struct-arg lang.func.many-args lang.init.compound-literal lang.expr.call
// ORACLE: any
#include <stdio.h>
typedef struct { int a, b; } P2;
static long sum_all(int a, int b, int c, int d, P2 s, P2 t, P2 u) {
  return a + b + c + d + s.a + s.b + t.a + t.b + u.a + u.b;
}
static long sum_more(int a, int b, int c, int d, int e, int f, P2 s, P2 t) {
  return a + b + c + d + e + f + s.a + s.b + t.a + t.b;
}
int main(void) {
  printf("%ld\n", sum_all(1, 2, 3, 4, (P2){5, 6}, (P2){7, 8}, (P2){9, 10}));
  printf("%ld\n", sum_more(1, 2, 3, 4, 5, 6, (P2){7, 8}, (P2){9, 10}));
  return 0;
}
