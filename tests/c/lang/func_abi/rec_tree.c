// FEATURES: lang.func.recursion lang.prog.data-structures lang.expr.call lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>
typedef struct Node { int val; struct Node *l, *r; } Node;
static Node *insert(Node *t, int v) {
  if (t == 0) {
    Node *n = malloc(sizeof *n);
    n->val = v;
    n->l = n->r = 0;
    return n;
  }
  if (v < t->val) t->l = insert(t->l, v); else t->r = insert(t->r, v);
  return t;
}
static void inorder(const Node *t) {
  if (t == 0) return;
  inorder(t->l);
  printf("%d ", t->val);
  inorder(t->r);
}
static int depth(const Node *t) {
  if (t == 0) return 0;
  int a = depth(t->l), b = depth(t->r);
  return 1 + (a > b ? a : b);
}
int main(void) {
  Node *t = 0;
  int v[] = {50, 30, 70, 20, 40, 60, 80, 35, 45};
  for (unsigned long i = 0; i < sizeof v / sizeof v[0]; i++) t = insert(t, v[i]);
  inorder(t);
  putchar('\n');
  printf("depth=%d\n", depth(t));
  return 0;
}
