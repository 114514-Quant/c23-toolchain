// FEATURES: lang.decl.storage-static
// static objects are zero-initialized (6.7.10p10)
#include <stdio.h>
static int si;
static char sc;
static int arr[4];
static int *sp;
int main(void) {
  printf("%d %d %d %d\n", si, sc, arr[2], sp != 0);
  return 0;
}
