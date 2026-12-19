// FEATURES: lang.decl.struct lang.decl.pointer-declarator lang.expr.addr-deref lang.expr.pointer-arith
// FEATURES: lang.func.recursion lang.stmt.while lang.stmt.for lang.expr.member
// MODE: run
// EXIT: 0
// ORACLE: any
/* Linked records: a singly linked list of student records kept sorted by
 * id, merged with a second list, deduplicated, reversed, and summarized;
 * plus a small doubly-linked deque built from the same node pool. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Rec Rec;
struct Rec {
  int id;
  const char *name;
  int score;
  Rec *next;
  Rec *prev;               /* used only by the deque */
};

static Rec *rec_new(int id, const char *name, int score) {
  Rec *r = malloc(sizeof *r);
  if (!r) { printf("oom\n"); exit(1); }
  r->id = id; r->name = name; r->score = score;
  r->next = r->prev = 0;
  return r;
}

/* insert keeping the list sorted by id; returns the new head */
static Rec *insert_sorted(Rec *head, Rec *r) {
  if (!head || r->id < head->id) {
    r->next = head;
    return r;
  }
  Rec *p = head;
  while (p->next && p->next->id < r->id) p = p->next;
  r->next = p->next;
  p->next = r;
  return head;
}

static Rec *find(Rec *head, int id) {
  for (Rec *p = head; p; p = p->next)
    if (p->id == id) return p;
  return 0;
}

/* remove nodes whose id appears twice in a row (adjacent duplicates) */
static int dedupe_adjacent(Rec *head) {
  int removed = 0;
  for (Rec *p = head; p && p->next; ) {
    if (p->id == p->next->id) {
      Rec *dead = p->next;
      p->next = dead->next;
      free(dead);
      removed++;
    } else {
      p = p->next;
    }
  }
  return removed;
}

static int length(const Rec *head) {
  int n = 0;
  for (const Rec *p = head; p; p = p->next) n++;
  return n;
}

static Rec *reverse(Rec *head) {
  Rec *prev = 0;
  while (head) {
    Rec *next = head->next;
    head->next = prev;
    prev = head;
    head = next;
  }
  return prev;
}

/* merge two sorted lists into one sorted list (stable, no new nodes) */
static Rec *merge_sorted(Rec *a, Rec *b) {
  Rec dummy;
  Rec *tail = &dummy;
  dummy.next = 0;
  while (a && b) {
    if (a->id <= b->id) { tail->next = a; a = a->next; }
    else                { tail->next = b; b = b->next; }
    tail = tail->next;
  }
  tail->next = a ? a : b;
  return dummy.next;
}

static void print_list(const char *label, const Rec *head) {
  printf("%s:", label);
  for (const Rec *p = head; p; p = p->next)
    printf(" %d/%s/%d", p->id, p->name, p->score);
  printf("\n");
}

/* --- doubly-linked deque over the same node type ------------------------- */

typedef struct { Rec *head, *tail; int n; } Deque;

static void dq_push_back(Deque *q, Rec *r) {
  r->next = 0;
  r->prev = q->tail;
  if (q->tail) q->tail->next = r; else q->head = r;
  q->tail = r;
  q->n++;
}

static Rec *dq_pop_front(Deque *q) {
  Rec *r = q->head;
  if (!r) return 0;
  q->head = r->next;
  if (q->head) q->head->prev = 0; else q->tail = 0;
  r->next = r->prev = 0;
  q->n--;
  return r;
}

int main(void) {
  static const int IDS[]  = { 12, 7, 19, 3, 7, 15, 12, 1 };
  static const char *NAMES[] = { "ada", "bo", "cyd", "di", "eve",
                                 "fay", "gus", "hal" };
  static const int SCORES[] = { 88, 72, 95, 60, 81, 77, 90, 66 };

  Rec *list = 0;
  for (unsigned i = 0; i < sizeof IDS / sizeof IDS[0]; i++)
    list = insert_sorted(list, rec_new(IDS[i], NAMES[i], SCORES[i]));

  print_list("sorted", list);
  printf("len=%d\n", length(list));
  printf("dedupe removed %d\n", dedupe_adjacent(list));
  print_list("deduped", list);

  Rec *hit = find(list, 15);
  printf("find 15: %s\n", hit ? hit->name : "none");
  printf("find 99: %s\n", find(list, 99) ? "found" : "none");

  /* second list, merged in */
  Rec *other = 0;
  int oids[] = { 2, 15, 40 };
  for (int i = 0; i < 3; i++)
    other = insert_sorted(other, rec_new(oids[i], "new", 50 + i));
  Rec *merged = merge_sorted(list, other);
  print_list("merged", merged);
  printf("merged len=%d\n", length(merged));

  Rec *rev = reverse(merged);
  print_list("reversed", rev);

  /* drain the reversed list through a deque: push all, pop half.
   * dq_push_back clears node->next, so save the link before pushing. */
  Deque q = {0, 0, 0};
  for (Rec *p = rev; p; ) {
    Rec *next = p->next;
    dq_push_back(&q, p);
    p = next;
  }
  printf("deque n=%d\n", q.n);
  for (int i = 0; i < 5; i++) {
    Rec *r = dq_pop_front(&q);
    if (r) printf("pop %d\n", r->id);
  }
  printf("deque n=%d head=%d tail=%d\n", q.n, q.head->id, q.tail->id);
  return 0;
}
