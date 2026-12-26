// FEATURES: lang.init.string-array lang.expr.string-literal-obj
// ORACLE: any
#include <stdio.h>
char a[] = "abc";
char *p = "abc";
int main(void) {
  a[0] = 'A';
  printf("%s %s %d %d\n", a, p, (int)sizeof a, (int)sizeof p);
  return 0;
}
