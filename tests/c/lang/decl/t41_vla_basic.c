// FEATURES: lang.decl.vla
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 5;
  int v[n];
  for (int i = 0; i < n; i++)
    v[i] = i + 1;
  int s = 0;
  for (int i = 0; i < n; i++)
    s += v[i];
  printf("%d %d %d\n", n, v[4], s);
  return 0;
}
