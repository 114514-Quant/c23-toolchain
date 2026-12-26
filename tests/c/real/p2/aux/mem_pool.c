/* mem_pool.c - bump arena and fixed-block free-list pool. */
#include "mem_pool.h"

#include <string.h>

void arena_init(Arena *a, unsigned char *buf, size_t cap) {
  a->base = buf;
  a->cap = cap;
  a->used = 0;
  a->allocs = 0;
  a->fails = 0;
}

void *arena_alloc(Arena *a, size_t n, size_t align) {
  size_t off = a->used;
  if (align == 0)
    align = 1;
  if (off % align != 0)
    off += align - off % align;
  if (n == 0 || off + n > a->cap) {
    a->fails++;
    return 0;
  }
  a->used = off + n;
  a->allocs++;
  return a->base + off;
}

void arena_reset(Arena *a) {
  a->used = 0;
}

void pool_init(Pool *p, unsigned char *buf, int blocks, size_t block) {
  int i;
  p->base = buf;
  p->block = block;
  p->fails = 0;
  p->in_use = 0;
  for (i = 0; i < blocks; i++) {
    int nxt = (i + 1 < blocks) ? i + 1 : -1;
    memcpy(buf + (size_t)i * block, &nxt, sizeof nxt);
  }
  p->count = blocks;
  p->free_head = (blocks > 0) ? 0 : -1;
}

void *pool_alloc(Pool *p) {
  int idx;
  if (p->free_head < 0) {
    p->fails++;
    return 0;
  }
  idx = p->free_head;
  memcpy(&p->free_head, p->base + (size_t)idx * p->block,
         sizeof p->free_head);
  p->in_use++;
  return p->base + (size_t)idx * p->block;
}

void pool_free(Pool *p, void *ptr) {
  int idx;
  if (ptr == 0)
    return;
  idx = (int)(((unsigned char *)ptr - p->base) / p->block);
  memcpy(ptr, &p->free_head, sizeof p->free_head);
  p->in_use--;
  p->free_head = idx;
}
