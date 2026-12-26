// FEATURES: lang.expr.sizeof
// MODE: run
#include <stdio.h>
struct S { int a; char b; };
int main(void) {
  printf("%zu %zu\n", sizeof(int *), sizeof(char *));
  printf("%zu %zu\n", sizeof(double *), sizeof(void *));
  printf("%zu\n", sizeof(long double *));
  int *p; char *c; void *v; double (*fp)(int);
  printf("%zu %zu %zu %zu\n", sizeof p, sizeof c, sizeof v, sizeof fp);
  printf("%zu\n", sizeof(struct S *));
  return 0;
}
