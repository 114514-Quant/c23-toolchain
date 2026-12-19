// FEATURES: lang.type.compat lang.decl.linkage-multi-tu
// FILES: aux/compat_struct.c
// MODE: run
// 6.2.7p1 - structs with the same members in the same order are compatible
#include <stdio.h>
struct point { int x; int y; };
int aux_sum(struct point p);
int main(void) {
  struct point p = {3, 4};
  printf("%d\n", aux_sum(p));
  return aux_sum(p) == 7 ? 0 : 1;
}
