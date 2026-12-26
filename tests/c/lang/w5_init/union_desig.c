// FEATURES: lang.init.union lang.init.designated
// ORACLE: any
#include <stdio.h>
union U { int i; double d; char c; };
int main(void) {
  union U u = {.c = 66};
  union U v = {.d = 1};
  printf("%d %d\n", u.c, (int)v.d);
  return 0;
}
