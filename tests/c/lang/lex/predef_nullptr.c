// FEATURES: lang.lex.predef-constants
// ORACLE: none
#include <stdio.h>
int main(void) {
  int *p = nullptr;
  printf("%d %d\n", p == 0, !p);
  printf("%d %d\n", p == (void *)0, p == nullptr);
  int x = 3;
  int *q = &x;
  printf("%d %d\n", q != nullptr, *q);
  return 0;
}
