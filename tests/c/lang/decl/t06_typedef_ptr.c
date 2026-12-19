// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int *intp;
typedef const char *cstr;
int main(void) {
  int x = 41, y = 1;
  intp p = &x;
  cstr s = "hi";
  *p = *p + y;
  printf("%d %s\n", x, s);
  intp q = p;
  printf("%d\n", *q);
  return 0;
}
