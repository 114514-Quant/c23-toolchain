// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.decl.struct lang.expr.subscript
// MODE: run
// ORACLE: any
// FILES: aux/hashmap.c
// Hash table with chaining and doubling rehash, in a separate translation unit.
#include <stdio.h>

#include "aux/hashmap.h"

int main(void) {
  static const char *keys[10] = {"alpha", "beta",    "gamma", "delta",   "epsilon",
                                 "zeta",  "eta",     "theta", "iota",    "kappa"};
  HashMap *m = hm_create(4);
  for (unsigned i = 0; i < 10; i++)
    hm_put(m, keys[i], (int)i + 1, 0);

  int old = 0;
  int updated = hm_put(m, "beta", 20, &old);
  printf("update beta: existed=%d old=%d\n", updated, old);
  int r1 = hm_remove(m, "delta");
  int r2 = hm_remove(m, "delta");
  printf("remove delta=%d remove delta=%d\n", r1, r2);

  for (unsigned i = 0; i < 10; i++) {
    int v = 0;
    if (hm_get(m, keys[i], &v))
      printf("%s=%d\n", keys[i], v);
    else
      printf("%s=?\n", keys[i]);
  }
  printf("size=%u buckets=%u\n", hm_size(m), hm_buckets(m));
  hm_free(m);
  return 0;
}
