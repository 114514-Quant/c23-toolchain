// FEATURES: lang.decl.linkage-multi-tu lang.decl.storage-extern
// FILES: aux/m02_one.c aux/m02_two.c
// Functions defined in other TUs, called via extern declarations.
#include <stdio.h>
extern int one(void);
extern int two(void);
int main(void) {
  printf("%d %d\n", one(), two());
  printf("%d\n", one() + two());
  return 0;
}
