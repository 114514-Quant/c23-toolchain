#include "heap.h"

#include <stdlib.h>

static void swap(long *x, long *y) {
  long t = *x;
  *x = *y;
  *y = t;
}

static void sift_up(MinHeap *h, unsigned i) {
  while (i > 0) {
    unsigned p = (i - 1) / 2;
    if (h->a[p] <= h->a[i])
      break;
    swap(&h->a[p], &h->a[i]);
    i = p;
  }
}

static void sift_down(MinHeap *h, unsigned i) {
  for (;;) {
    unsigned l = 2 * i + 1, r = l + 1, m = i;
    if (l < h->n && h->a[l] < h->a[m])
      m = l;
    if (r < h->n && h->a[r] < h->a[m])
      m = r;
    if (m == i)
      break;
    swap(&h->a[i], &h->a[m]);
    i = m;
  }
}

void heap_init(MinHeap *h, unsigned cap) {
  if (cap == 0)
    cap = 1;
  h->a = malloc((size_t)cap * sizeof *h->a);
  if (!h->a)
    exit(1);
  h->n = 0;
  h->cap = cap;
}

void heap_push(MinHeap *h, long v) {
  if (h->n == h->cap) {
    unsigned nc = h->cap * 2;
    long *na = realloc(h->a, (size_t)nc * sizeof *na);
    if (!na)
      exit(1);
    h->a = na;
    h->cap = nc;
  }
  h->a[h->n] = v;
  sift_up(h, h->n);
  h->n++;
}

long heap_pop(MinHeap *h) {
  if (h->n == 0)
    exit(1);
  long top = h->a[0];
  h->n--;
  if (h->n) {
    h->a[0] = h->a[h->n];
    sift_down(h, 0);
  }
  return top;
}

unsigned heap_size(const MinHeap *h) { return h->n; }

void heap_free(MinHeap *h) {
  free(h->a);
  h->a = 0;
  h->n = h->cap = 0;
}
