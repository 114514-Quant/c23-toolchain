// FEATURES: lang.stmt.labels-c23 lang.stmt.goto
// MODE: run
// ORACLE: none
#include <stdio.h>
int main(void) {
  /* C23: a label can appear before a declaration */
  int n = 0;
  goto decl;
top:
  {
    int inner = n * 2;
    printf("inner=%d\n", inner);
  }
  n++;
  if (n < 2)
    goto top;
  return 0;
decl:
  int d = 40;
  n = d + 2;
  printf("d=%d n=%d\n", d, n);
  goto top;
}
