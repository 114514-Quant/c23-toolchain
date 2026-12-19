// FEATURES: lang.lex.predef-constants
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int *p = nullptr;
  long *q = nullptr;
  if (p == nullptr && q == nullptr) printf("null\n");
  if (p == 0) printf("zero\n");
  if (!p) printf("not\n");
  return 0;
}
