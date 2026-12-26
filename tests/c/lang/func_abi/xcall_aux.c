// FEATURES: lang.decl.linkage-multi-tu lang.prog.multi-file lang.func.many-args lang.func.struct-ret
// FILES: aux/abi_helper.c
// ORACLE: any
#include <stdio.h>
#include "aux/abi_helper.h"
int main(void) {
  printf("%ld\n", aux_sum10(1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
  R2 r = aux_mk(3, 4);
  printf("%d %d\n", r.a, r.b);
  printf("%d\n", aux_apply(r, 5));
  return 0;
}
