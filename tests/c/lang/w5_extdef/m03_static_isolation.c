// FEATURES: lang.decl.storage-static lang.decl.linkage-multi-tu
// FILES: aux/m03_other.c
// static objects in different TUs are independent.
#include <stdio.h>
static int x = 100;
extern int get_x(void);
int main(void) {
  printf("%d %d\n", get_x(), x);
  x = 101;
  printf("%d %d\n", get_x(), x);
  return 0;
}
