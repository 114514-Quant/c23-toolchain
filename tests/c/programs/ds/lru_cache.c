// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.decl.struct
// MODE: run
// ORACLE: any
// FILES: aux/lru.c
// LRU cache (hash index + recency list) in a separate translation unit.
#include <stdio.h>

#include "aux/lru.h"

int main(void) {
  LRU *c = lru_create(3);
  int ev = -1, v = 0;

  int r;
  r = lru_put(c, 1, 10, &ev);
  printf("put 1 evict=%d\n", r ? ev : -1);
  r = lru_put(c, 2, 20, &ev);
  printf("put 2 evict=%d\n", r ? ev : -1);
  r = lru_put(c, 3, 30, &ev);
  printf("put 3 evict=%d\n", r ? ev : -1);
  r = lru_get(c, 1, &v);
  printf("get 1 = %d\n", r ? v : -1);
  r = lru_put(c, 4, 40, &ev);
  printf("put 4 evict=%d\n", r ? ev : -1);
  r = lru_get(c, 2, &v);
  printf("get 2 = %s\n", r ? "hit" : "miss");
  r = lru_put(c, 5, 50, &ev);
  printf("put 5 evict=%d\n", r ? ev : -1);
  r = lru_get(c, 3, &v);
  printf("get 3 = %s\n", r ? "hit" : "miss");
  r = lru_get(c, 1, &v);
  printf("get 1 = %d\n", r ? v : -1);
  r = lru_get(c, 4, &v);
  printf("get 4 = %s\n", r ? "hit" : "miss");
  r = lru_get(c, 5, &v);
  printf("get 5 = %d\n", r ? v : -1);
  printf("size=%u\n", lru_size(c));
  lru_free(c);
  return 0;
}
