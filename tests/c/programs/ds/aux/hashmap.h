#ifndef HASHMAP_H
#define HASHMAP_H

/* string-keyed chained hash table with automatic doubling */
typedef struct HashMap HashMap;

HashMap *hm_create(unsigned buckets);
/* returns 1 if the key existed (old value in *old), 0 if newly inserted */
int hm_put(HashMap *m, const char *key, int val, int *old);
int hm_get(const HashMap *m, const char *key, int *out); /* 1 = found */
int hm_remove(HashMap *m, const char *key);              /* 1 = removed */
unsigned hm_size(const HashMap *m);
unsigned hm_buckets(const HashMap *m);
void hm_free(HashMap *m);

#endif
