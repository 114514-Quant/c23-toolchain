#ifndef LRU_H
#define LRU_H

/* LRU cache: int key -> int value, fixed capacity, O(1) get/put */
typedef struct LRU LRU;

LRU *lru_create(unsigned cap);
/* 1 = hit (value in *out, entry becomes most recent), 0 = miss */
int lru_get(LRU *c, int key, int *out);
/* insert/update; 1 = an eviction happened (evicted key in *evicted) */
int lru_put(LRU *c, int key, int val, int *evicted);
unsigned lru_size(const LRU *c);
void lru_free(LRU *c);

#endif
