// FEATURES: lang.decl.pointer-declarator lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 1, b = 2, c = 3;
  int *arr[3];
  arr[0] = &a;
  arr[1] = &b;
  arr[2] = &c;
  int sum = 0;
  for (int i = 0; i < 3; i++) sum += *arr[i];
  printf("%d %d %d %d\n", *arr[0], *arr[1], *arr[2], sum);
  return 0;
}
