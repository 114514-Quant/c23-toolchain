// FEATURES: lang.decl.linkage-multi-tu lang.decl.storage-static
// FILES: aux/m03_other.c
// File-scope static objects in different TUs are distinct objects.
#include <stdio.h>
static int hidden = 1;
int read_main(void) { return hidden; }
int read_aux(void);
int bump_aux(void);
int main(void) {
  printf("%d\n", read_main());
  printf("%d\n", read_aux());
  printf("%d\n", bump_aux());
  printf("%d\n", read_aux());
  printf("%d\n", read_main());
  return 0;
}
