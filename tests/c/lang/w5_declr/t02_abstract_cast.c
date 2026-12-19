// FEATURES: lang.decl.abstract-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 42;
  int *p = (int *)(void *)&x;
  int (*fp)(void) = (int (*)(void))0;
  printf("%d %d\n", *p, fp == 0);
  return 0;
}
