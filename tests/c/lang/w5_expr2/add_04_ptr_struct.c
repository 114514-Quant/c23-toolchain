// FEATURES: lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
#include <stddef.h>
struct S { int x; char c; long l; };
int main(void) {
  struct S s[3] = {{1, 'a', 10}, {2, 'b', 20}, {3, 'c', 30}};
  struct S *p = s;
  printf("%d\n", p->x);
  printf("%d\n", (p + 2)->x);
  printf("%c\n", (p + 1)->c);
  printf("%ld\n", (p + 2)->l);
  printf("%td\n", (char *)(s + 1) - (char *)s);
  printf("%zu\n", sizeof(struct S));
  printf("%d\n", &s[2] - &s[0]);
  p++;
  printf("%d\n", p->x + (p + 1)->x);
  return 0;
}
