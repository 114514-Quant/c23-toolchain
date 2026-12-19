// FEATURES: lang.init.static-address lang.decl.struct
#include <stdio.h>
struct Node { int v; struct Node *next; };
static struct Node n3 = {3, 0};
static struct Node n2 = {2, &n3};
static struct Node n1 = {1, &n2};
int main(void) {
  int sum = 0;
  for (struct Node *p = &n1; p; p = p->next) { printf("%d ", p->v); sum += p->v; }
  printf("\nsum=%d\n", sum);
  return 0;
}
