// FEATURES: lang.decl.tag-scope lang.decl.struct lang.expr.member lang.stmt.for
// ORACLE: any
#include <stdio.h>

struct Item { int val; struct Item *next; };

int main(void) {
  _Static_assert(sizeof(struct Item) == 16, "item");
  struct Item c = { 30, 0 };
  struct Item b = { 20, &c };
  struct Item a = { 10, &b };
  int sum = 0, count = 0;
  for (struct Item *p = &a; p; p = p->next) { sum += p->val; count++; }
  printf("%d %d\n", sum, count);
  return 0;
}
