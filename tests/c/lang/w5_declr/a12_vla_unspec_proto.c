// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
/* VLA of unspecified size in a prototype, definite size in the definition */
int sum(int n, int a[*]);
int sum(int n, int a[n]) {
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}
int main(void) {
  int a[4] = {10, 20, 11, 1};
  printf("%d\n", sum(4, a));
  return 0;
}
