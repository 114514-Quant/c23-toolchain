// FEATURES: lang.prog.data-structures lang.decl.struct lang.expr.member lang.expr.pointer-arith lang.func.recursion lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
// Singly linked list: sorted insert, reverse, delete, length, sum.
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
  int val;
  struct Node *next;
} Node;

static Node *sorted_insert(Node *head, int v) {
  Node *n = malloc(sizeof *n);
  if (!n)
    exit(1);
  n->val = v;
  Node **pp = &head;
  while (*pp && (*pp)->val < v)
    pp = &(*pp)->next;
  n->next = *pp;
  *pp = n;
  return head;
}

static Node *reverse(Node *head) {
  Node *prev = 0;
  while (head) {
    Node *nx = head->next;
    head->next = prev;
    prev = head;
    head = nx;
  }
  return prev;
}

static Node *drop_all(Node *head, int v) {
  Node **pp = &head;
  while (*pp) {
    if ((*pp)->val == v) {
      Node *dead = *pp;
      *pp = dead->next;
      free(dead);
    } else {
      pp = &(*pp)->next;
    }
  }
  return head;
}

static int length(const Node *head) {
  int n = 0;
  for (; head; head = head->next)
    n++;
  return n;
}

static void print_list(const Node *head) {
  for (; head; head = head->next)
    printf("%d ", head->val);
  putchar('\n');
}

int main(void) {
  static const int vals[] = {5, 3, 8, 1, 9, 3, 6, 2, 8, 0};
  Node *list = 0;
  for (unsigned i = 0; i < sizeof vals / sizeof vals[0]; i++)
    list = sorted_insert(list, vals[i]);
  print_list(list);
  printf("len=%d\n", length(list));

  list = reverse(list);
  print_list(list);

  list = drop_all(list, 8);
  list = drop_all(list, 0);
  print_list(list);
  printf("len=%d\n", length(list));

  int sum = 0;
  for (const Node *p = list; p; p = p->next)
    sum += p->val;
  printf("sum=%d\n", sum);

  while (list) {
    Node *nx = list->next;
    free(list);
    list = nx;
  }
  return 0;
}
