// FEATURES: lang.decl.tag-scope lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

struct Node; /* forward declaration */
struct Node *next_node(struct Node *n);
struct Node { int v; struct Node *next; }; /* completed later */

static struct Node b = { 2, 0 };
static struct Node a = { 1, &b };

int main(void) {
  _Static_assert(sizeof(struct Node) == 16, "node");
  struct Node *p = &a;
  printf("%d %d\n", p->v, p->next->v);
  p = next_node(p);
  printf("%d\n", p->v);
  return 0;
}
struct Node *next_node(struct Node *n) { return n->next; }
