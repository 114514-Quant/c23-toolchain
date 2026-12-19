#ifndef HEAP_H
#define HEAP_H

/* binary min-heap of long values */
typedef struct {
  long *a;
  unsigned n, cap;
} MinHeap;

void heap_init(MinHeap *h, unsigned cap);
void heap_push(MinHeap *h, long v);
long heap_pop(MinHeap *h); /* exits(1) when empty */
unsigned heap_size(const MinHeap *h);
void heap_free(MinHeap *h);

#endif
