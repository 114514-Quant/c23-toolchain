// r09: __typeof__ / typeof / __typeof_unqual__ conformance.  The operand of typeof is not
// evaluated; arrays keep their array type; a string literal has type char[N+1].
// FEATURES: lang.gnu.typeof lang.expr.sizeof
// ORACLE: none
// (gcc 13 and clang 15 do not implement __typeof_unqual__; gcc 14 prints the same output)
#include <stdio.h>
int cnt = 0;
int f(void) { cnt++; return 5; }
struct T { int a; __typeof__(int) b; };
int main(void) {
  int x = 1;
  double d = 2.5;
  int a[5];
  __typeof__(x) y = 2;                 /* int */
  __typeof__(d) e = 3.5;               /* double */
  __typeof__(a) b;                     /* int[5] */
  __typeof__(&x) q = &x;               /* int * */
  __typeof__(f()) v = 1;               /* int, operand not evaluated */
  __typeof__("hi") s;                  /* char[3] */
  const int ci = 5;
  __typeof_unqual__(ci) uq = 6;
  uq = 7;
  printf("%zu %zu %zu %zu\n", sizeof(y), sizeof(e), sizeof(b), sizeof(q));
  printf("%zu\n", sizeof(s));
  printf("%d %d\n", cnt, v);           /* 0 1 */
  printf("%d\n", uq);                  /* 7 */
  struct T t = {1, 2};
  printf("%d %d\n", t.a, t.b);
  return 0;
}
