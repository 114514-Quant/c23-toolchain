// FEATURES: lang.init.compound-literal
#include <stdio.h>
struct Node { int v; struct Node *next; };
int main(void) {
  struct Node *head = &(struct Node){1, &(struct Node){2, 0}};
  struct Node *arr = (struct Node[]){ {5, 0}, {6, 0} };
  printf("%d %d\n", head->v, head->next->v);
  printf("%d %d\n", arr[0].v, arr[1].v);
  return 0;
}
