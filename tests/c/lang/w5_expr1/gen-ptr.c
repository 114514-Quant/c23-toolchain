// FEATURES: lang.expr.generic
// ORACLE: any
#include <stdio.h>
int main(void) {
  int *p = 0;
  char *s = 0;
  double *dp = 0;
  int (*fp)(void) = 0;
  printf("%d %d %d %d %d\n",
         _Generic(p, int *: 1, char *: 2, double *: 3, default: 0),
         _Generic(s, int *: 1, char *: 2, double *: 3, default: 0),
         _Generic(dp, int *: 1, char *: 2, double *: 3, default: 0),
         _Generic(fp, int *: 1, char *: 2, default: 0),
         _Generic("hi", char *: 4, const char *: 5, default: 0));
  return 0;
}
