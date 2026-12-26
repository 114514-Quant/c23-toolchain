// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
#include <stddef.h>
int main(void) {
  int *p = NULL;
  int x = 5;
  int *q = &x;
  printf("%d %d %d\n", p == NULL, q != NULL, p == (int *)0);
  return 0;
}
