#include "lru.h"

#include <stdlib.h>

#define BUCKETS 16 /* power of two, >= 2*cap for the sizes we test */

typedef struct Node {
  int key, val;
  struct Node *prev, *next; /* recency list: head = MRU, tail = LRU */
  struct Node *hnext;       /* hash chain */
} Node;

struct LRU {
  Node *tab[BUCKETS];
  Node *head, *tail;
  unsigned cap, size;
};

static unsigned bucket_of(int key) { return (unsigned)key % BUCKETS; }

LRU *lru_create(unsigned cap) {
  if (cap == 0)
    cap = 1;
  LRU *c = malloc(sizeof *c);
  if (!c)
    exit(1);
  for (unsigned i = 0; i < BUCKETS; i++)
    c->tab[i] = 0;
  c->head = c->tail = 0;
  c->cap = cap;
  c->size = 0;
  return c;
}

static Node *find_node(LRU *c, int key) {
  for (Node *e = c->tab[bucket_of(key)]; e; e = e->hnext)
    if (e->key == key)
      return e;
  return 0;
}

static void detach(LRU *c, Node *n) {
  if (n->prev)
    n->prev->next = n->next;
  else
    c->head = n->next;
  if (n->next)
    n->next->prev = n->prev;
  else
    c->tail = n->prev;
  n->prev = n->next = 0;
}

static void push_front(LRU *c, Node *n) {
  n->next = c->head;
  n->prev = 0;
  if (c->head)
    c->head->prev = n;
  c->head = n;
  if (!c->tail)
    c->tail = n;
}

int lru_get(LRU *c, int key, int *out) {
  Node *n = find_node(c, key);
  if (!n)
    return 0;
  detach(c, n);
  push_front(c, n);
  *out = n->val;
  return 1;
}

int lru_put(LRU *c, int key, int val, int *evicted) {
  Node *n = find_node(c, key);
  if (n) {
    n->val = val;
    detach(c, n);
    push_front(c, n);
    return 0;
  }
  int did_evict = 0;
  if (c->size == c->cap) {
    Node *old = c->tail;
    detach(c, old);
    if (evicted)
      *evicted = old->key;
    /* unlink from hash chain */
    Node **pp = &c->tab[bucket_of(old->key)];
    while (*pp != old)
      pp = &(*pp)->hnext;
    *pp = old->hnext;
    free(old);
    c->size--;
    did_evict = 1;
  } else if (evicted) {
    *evicted = -1;
  }
  Node *n2 = malloc(sizeof *n2);
  if (!n2)
    exit(1);
  n2->key = key;
  n2->val = val;
  n2->prev = n2->next = 0;
  n2->hnext = c->tab[bucket_of(key)];
  c->tab[bucket_of(key)] = n2;
  push_front(c, n2);
  c->size++;
  return did_evict;
}

unsigned lru_size(const LRU *c) { return c->size; }

void lru_free(LRU *c) {
  Node *p = c->head;
  while (p) {
    Node *nx = p->next;
    free(p);
    p = nx;
  }
  free(c);
}
