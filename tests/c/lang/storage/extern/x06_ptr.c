// FEATURES: lang.decl.storage-extern lang.init.static-address
// extern pointer object; definition with an address constant.
#include <stdio.h>
int cell = 12;
extern int *pp;
int *pp = &cell;
int main(void) {
  printf("%d %d\n", *pp, pp == &cell);
  *pp = 20;
  printf("%d\n", cell);
  return 0;
}
