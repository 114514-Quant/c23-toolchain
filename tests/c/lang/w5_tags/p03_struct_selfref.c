// FEATURES: lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

struct Node { int v; struct Node *next; };

int main(void) {
  struct Node c = { 3, 0 };
  struct Node b = { 2, &c };
  struct Node a = { 1, &b };
  struct Node *p = &a;
  int sum = 0;
  while (p) { sum += p->v; p = p->next; }
  printf("%d\n", sum);
  return 0;
}
