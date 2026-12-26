// FEATURES: lang.prog.data-structures lang.prog.multi-file lang.expr.subscript lang.stmt.for
// MODE: run
// ORACLE: any
// FILES: aux/heap.c
// Min-heap in a separate translation unit (aux/heap.c): pops come out sorted; heapsort.
#include <stdio.h>

#include "aux/heap.h"

int main(void) {
  static const long vals[8] = {12, 3, 9, 14, 7, 1, 8, 11};
  MinHeap h;
  heap_init(&h, 4);
  for (unsigned i = 0; i < 8; i++)
    heap_push(&h, vals[i]);
  printf("drain:");
  while (heap_size(&h))
    printf(" %ld", heap_pop(&h));
  printf("\n");

  static const long arr[10] = {42, -7, 19, 0, 88, 5, 5, -23, 23, 6};
  MinHeap s;
  heap_init(&s, 10);
  for (unsigned i = 0; i < 10; i++)
    heap_push(&s, arr[i]);
  printf("sorted:");
  for (unsigned i = 0; i < 10; i++)
    printf(" %ld", heap_pop(&s));
  printf("\n");
  heap_free(&s);

  heap_push(&h, 5);
  heap_push(&h, 3);
  heap_push(&h, 8);
  long a = heap_pop(&h);
  heap_push(&h, 1);
  long b = heap_pop(&h);
  long c = heap_pop(&h);
  long d = heap_pop(&h);
  printf("inter: %ld %ld %ld %ld size=%u\n", a, b, c, d, heap_size(&h));
  heap_free(&h);
  return 0;
}
