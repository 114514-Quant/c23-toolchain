// FEATURES: lang.decl.linkage-multi-tu lang.decl.storage-extern
// FILES: aux/m01_other.c
// An object defined in another TU, reached via extern.
#include <stdio.h>
extern int shared;
extern int bump(void);
int main(void) {
  printf("%d\n", shared);
  printf("%d\n", bump());
  printf("%d\n", shared);
  return 0;
}
