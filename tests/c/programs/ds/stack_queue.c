// FEATURES: lang.prog.data-structures lang.decl.struct lang.expr.member lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
// LIFO stack and FIFO queue built on singly linked nodes.
#include <stdio.h>
#include <stdlib.h>

typedef struct N {
  int v;
  struct N *next;
} N;

typedef struct {
  N *top;
  unsigned size;
} Stack;

typedef struct {
  N *head, *tail;
  unsigned size;
} Queue;

static void push(Stack *s, int v) {
  N *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->v = v;
  n->next = s->top;
  s->top = n;
  s->size++;
}

static int pop(Stack *s) {
  N *n = s->top;
  int v = n->v;
  s->top = n->next;
  free(n);
  s->size--;
  return v;
}

static void enq(Queue *q, int v) {
  N *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->v = v;
  n->next = 0;
  if (q->tail)
    q->tail->next = n;
  else
    q->head = n;
  q->tail = n;
  q->size++;
}

static int deq(Queue *q) {
  N *n = q->head;
  int v = n->v;
  q->head = n->next;
  if (!q->head)
    q->tail = 0;
  free(n);
  q->size--;
  return v;
}

int main(void) {
  Stack s = {0, 0};
  Queue q = {0, 0, 0};
  for (int i = 1; i <= 6; i++) {
    push(&s, i);
    enq(&q, i * i);
  }
  printf("stack size=%u:", s.size);
  while (s.size)
    printf(" %d", pop(&s));
  printf("\nqueue size=%u:", q.size);
  while (q.size)
    printf(" %d", deq(&q));
  printf("\n");

  static const int seq[6] = {3, 1, 4, 1, 5, 9};
  for (unsigned i = 0; i < 6; i++) {
    push(&s, seq[i]);
    enq(&q, seq[i]);
  }
  int a = pop(&s);
  int b = pop(&s);
  printf("stack pops: %d %d\n", a, b);
  int c = deq(&q);
  int d = deq(&q);
  printf("queue deqs: %d %d\n", c, d);
  printf("sizes: stack=%u queue=%u\n", s.size, q.size);
  return 0;
}
