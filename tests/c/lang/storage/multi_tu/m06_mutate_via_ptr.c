// FEATURES: lang.decl.linkage-multi-tu
// FILES: aux/m06_holder.c
// Sharing an object across TUs through its address.
#include <stdio.h>
extern int cell;
int *cell_ptr(void);
int main(void) {
  printf("%d\n", cell);
  *cell_ptr() = 50;
  printf("%d\n", cell);
  printf("%d\n", *(cell_ptr()));
  return 0;
}
