// FEATURES: lang.decl.linkage-multi-tu
// FILES: aux/m01_other.c
// An object and a function defined in another translation unit, reached via extern.
#include <stdio.h>
extern int shared;
int bump(int);
int main(void) {
  printf("%d\n", shared);
  printf("%d\n", bump(2));
  printf("%d\n", shared);
  return 0;
}
