// FEATURES: lang.decl.tentative
// An incomplete tentative array type completed by a later declaration.
#include <stdio.h>
int a[];
int a[3] = {1, 2, 3};
int main(void) {
  printf("%zu %d %d %d\n", sizeof(a), a[0], a[1], a[2]);
  return 0;
}
