// FEATURES: lang.prog.data-structures lang.decl.struct lang.expr.member lang.stmt.for lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
// Doubly linked list used as a deque: push/pop at both ends, middle removal.
#include <stdio.h>
#include <stdlib.h>

typedef struct DNode {
  int val;
  struct DNode *prev, *next;
} DNode;

typedef struct {
  DNode *head, *tail;
  unsigned len;
} Deque;

static void push_front(Deque *d, int v) {
  DNode *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->val = v;
  n->prev = 0;
  n->next = d->head;
  if (d->head)
    d->head->prev = n;
  else
    d->tail = n;
  d->head = n;
  d->len++;
}

static void push_back(Deque *d, int v) {
  DNode *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->val = v;
  n->next = 0;
  n->prev = d->tail;
  if (d->tail)
    d->tail->next = n;
  else
    d->head = n;
  d->tail = n;
  d->len++;
}

static int pop_front(Deque *d) {
  DNode *n = d->head;
  int v = n->val;
  d->head = n->next;
  if (d->head)
    d->head->prev = 0;
  else
    d->tail = 0;
  free(n);
  d->len--;
  return v;
}

static int pop_back(Deque *d) {
  DNode *n = d->tail;
  int v = n->val;
  d->tail = n->prev;
  if (d->tail)
    d->tail->next = 0;
  else
    d->head = 0;
  free(n);
  d->len--;
  return v;
}

static void remove_first(Deque *d, int v) {
  for (DNode *p = d->head; p; p = p->next) {
    if (p->val == v) {
      if (p->prev)
        p->prev->next = p->next;
      else
        d->head = p->next;
      if (p->next)
        p->next->prev = p->prev;
      else
        d->tail = p->prev;
      free(p);
      d->len--;
      return;
    }
  }
}

static void print_fwd(const Deque *d) {
  printf("fwd(%u):", d->len);
  for (const DNode *p = d->head; p; p = p->next)
    printf(" %d", p->val);
  putchar('\n');
}

static void print_rev(const Deque *d) {
  printf("rev(%u):", d->len);
  for (const DNode *p = d->tail; p; p = p->prev)
    printf(" %d", p->val);
  putchar('\n');
}

int main(void) {
  Deque d = {0, 0, 0};
  for (int i = 1; i <= 4; i++) {
    push_back(&d, i * 10);
    push_front(&d, -i);
  }
  print_fwd(&d);
  print_rev(&d);
  int pf = pop_front(&d), pb = pop_back(&d);
  printf("popf=%d popb=%d\n", pf, pb);
  remove_first(&d, 20);
  print_fwd(&d);
  remove_first(&d, 99);
  print_rev(&d);
  printf("drain:");
  while (d.len)
    printf(" %d", pop_back(&d));
  printf("\nlen=%u\n", d.len);
  return 0;
}
