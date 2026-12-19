// FEATURES: lang.decl.typedef lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
typedef int arr4[4];
typedef int (*fp1)(int);
static int inc(int v) { return v + 1; }
int main(void) {
  arr4 a = {1, 2, 3, 4};
  fp1 f = inc;
  int s = 0;
  for (int i = 0; i < 4; i++) s += a[i];
  printf("%d %d\n", s, f(40));
  return 0;
}
