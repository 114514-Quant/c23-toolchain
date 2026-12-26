// FEATURES: lang.decl.tentative
// Tentative definitions of an array with a complete type.
#include <stdio.h>
int a[4];
int a[4];
int main(void) {
  printf("%zu %d %d\n", sizeof(a), a[0], a[3]);
  a[0] = 9; a[3] = 1;
  printf("%d %d\n", a[0], a[3]);
  return 0;
}
