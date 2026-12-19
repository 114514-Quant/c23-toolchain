// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct Node { int v; struct Node *next; };
constexpr struct Node *NIL = 0;
static struct Node head = { 1, NIL };
int main(void) {
  printf("%d %d\n", head.v, head.next == NIL);
  return 0;
}
