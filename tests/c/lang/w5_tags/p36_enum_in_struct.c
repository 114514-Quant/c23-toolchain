// FEATURES: lang.decl.enum lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

enum Kind { K_NUM, K_STR };
struct Item { enum Kind k; union { long num; const char *str; }; };

int main(void) {
  struct Item a = { K_NUM, { 42 } };
  struct Item b = { K_STR, { (long)"hi" } };
  printf("%d %ld\n", (int)a.k, a.num);
  printf("%d %s\n", (int)b.k, b.str);
  return 0;
}
