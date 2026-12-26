// FEATURES: lang.decl.storage-static
// MODE: run
// 6.2.4p3 + 6.7.10p10 - static objects are zero-initialized
#include <stdio.h>
struct S { int a; int b; };
static int i;
static int arr[4];
static struct S s;
static int *p;
int main(void) {
  printf("%d %d %d %d %d\n", i == 0, arr[2] == 0, s.b == 0, p == 0, arr[3] == 0);
  return 0;
}
