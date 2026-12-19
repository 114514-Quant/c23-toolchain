// FEATURES: lang.decl.complex-declarator lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int (*p)[3] = m; /* pointer to array of 3 int */
  p++;             /* now points at m[1] */
  int s = 0;
  for (int j = 0; j < 3; j++) s += (*p)[j];
  printf("%d %d\n", (*p)[0], s);
  return 0;
}
