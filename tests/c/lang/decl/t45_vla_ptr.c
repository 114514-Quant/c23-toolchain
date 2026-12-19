// FEATURES: lang.decl.vla lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 3;
  int v[n];
  for (int i = 0; i < n; i++)
    v[i] = i * i;
  int (*p)[n] = &v;
  printf("%d %zu\n", (*p)[2], sizeof *p);
  return 0;
}
