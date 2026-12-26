/* mem_pool.h - bump arena and fixed-block free-list pool.
 *
 * Two classic sub-allocators over caller-owned static buffers: an
 * arena that bumps forward with base-relative alignment, and a pool
 * that recycles equal-size blocks through a free list embedded in
 * the free blocks themselves.
 */
#ifndef MEM_POOL_H
#define MEM_POOL_H

#include <stddef.h>

typedef struct {
  unsigned char *base;
  size_t cap;
  size_t used;
  int allocs;
  int fails;
} Arena;

typedef struct {
  unsigned char *base;
  size_t block;
  int count;
  int free_head;
  int in_use;
  int fails;
} Pool;

void arena_init(Arena *a, unsigned char *buf, size_t cap);
void *arena_alloc(Arena *a, size_t n, size_t align);
void arena_reset(Arena *a);

void pool_init(Pool *p, unsigned char *buf, int blocks, size_t block);
void *pool_alloc(Pool *p);
void pool_free(Pool *p, void *ptr);

/* Bytes still available in the arena (zero after exhaustion). */
static inline size_t arena_spare(const Arena *a) { return a->cap - a->used; }

#endif
