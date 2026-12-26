// FEATURES: lang.expr.generic lang.type.pointer-conv
// MODE: run
#include <stdio.h>
#define PT(x) _Generic((x), int *: "intp", const int *: "cintp", char *: "charp", const char *: "ccharp", void *: "voidp", default: "none")
int main(void) {
  int *ip = 0; const int *cip = 0; char *cp = 0; const char *ccp = 0; void *vp = 0; double *dp = 0;
  printf("%s %s\n", PT(ip), PT(cip));
  printf("%s %s\n", PT(ccp), PT(cp));
  printf("%s %s\n", PT(vp), PT(dp));
  return 0;
}
