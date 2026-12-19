// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 4;
  int a[n];
  for (int i = 0; i < n; i++) a[i] = i * 2;
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  printf("%d\n", s);
  return 0;
}
