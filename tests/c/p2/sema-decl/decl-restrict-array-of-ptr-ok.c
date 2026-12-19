// FEATURES: lang.type.qualifiers lang.decl.array-declarator
// ORACLE: gcc
// restrict qualifies the pointer elements of an array.
#include <stdio.h>
int main(void) {
  int a = 1, b = 2, c = 3;
  int * restrict p[3] = { &a, &b, &c };
  int s = 0;
  for (int i = 0; i < 3; i++) s += *p[i];
  printf("%d\n", s);
  return 0;
}
