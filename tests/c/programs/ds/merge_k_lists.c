// FEATURES: lang.prog.data-structures lang.decl.struct lang.expr.member lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
// Merge k sorted singly linked lists using an explicit binary min-heap of nodes.
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
  int val;
  struct Node *next;
} Node;

#define K 4
#define HEAP_CAP 64

static Node *heap[HEAP_CAP];
static unsigned heap_n;

static void heap_push(Node *n) {
  unsigned i = heap_n++;
  while (i > 0) {
    unsigned p = (i - 1) / 2;
    if (heap[p]->val <= n->val)
      break;
    heap[i] = heap[p];
    i = p;
  }
  heap[i] = n;
}

static Node *heap_pop(void) {
  Node *top = heap[0];
  heap_n--;
  if (heap_n) {
    heap[0] = heap[heap_n]; /* move the last element to the root */
    unsigned i = 0;
    for (;;) {
      unsigned l = 2 * i + 1, r = l + 1, m = i;
      if (l < heap_n && heap[l]->val < heap[m]->val)
        m = l;
      if (r < heap_n && heap[r]->val < heap[m]->val)
        m = r;
      if (m == i)
        break;
      Node *tmp = heap[i];
      heap[i] = heap[m];
      heap[m] = tmp;
      i = m;
    }
  }
  return top;
}

static Node *cons(int v, Node *next) {
  Node *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->val = v;
  n->next = next;
  return n;
}

int main(void) {
  /* sorted input lists */
  Node *lists[K];
  lists[0] = cons(1, cons(4, cons(7, cons(10, 0))));
  lists[1] = cons(2, cons(3, cons(11, 0)));
  lists[2] = cons(0, cons(5, cons(6, cons(8, cons(9, 0)))));
  lists[3] = cons(12, cons(13, 0));

  for (unsigned i = 0; i < K; i++)
    if (lists[i])
      heap_push(lists[i]);

  printf("merged:");
  unsigned popped = 0;
  while (heap_n) {
    Node *n = heap_pop();
    printf(" %d", n->val);
    popped++;
    if (n->next)
      heap_push(n->next);
    free(n);
  }
  printf("\npopped=%u\n", popped);

  return 0;
}
