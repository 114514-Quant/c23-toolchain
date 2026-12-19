// FEATURES: lang.init.zero-fill lang.decl.storage-static
// ORACLE: any
#include <stdio.h>
struct S { int a; char *s; };
static int i;
static double d;
static int arr[4];
static int *p;
static struct S s;
int main(void) {
  printf("%d %d %d %d %d\n", i, (int)d, arr[3], p == 0, s.a);
  return 0;
}
