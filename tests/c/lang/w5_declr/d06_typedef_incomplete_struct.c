// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef struct Node Node;
struct Node { int val; Node *next; };
int main(void) {
  Node n2 = {2, 0};
  Node n1 = {1, &n2};
  printf("%d %d\n", n1.val, n1.next->val);
  return 0;
}
