// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 5, y = 6;
  const int *p = &x;       /* pointer to const int */
  int *const q = &y;       /* const pointer to int */
  const int *const r = &x; /* const pointer to const int */
  x = 10;                  /* x itself is not const */
  y = 11;
  printf("%d %d %d %d\n", *p, *q, *r, x + y);
  return 0;
}
