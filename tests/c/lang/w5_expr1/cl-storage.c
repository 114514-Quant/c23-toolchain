// FEATURES: lang.init.compound-literal-storage
// ORACLE: any
#include <stdio.h>
/* C23 6.5.2.5: a compound literal may have a storage-class specifier;
   a static compound literal has static storage duration and denotes
   one object for every evaluation */
int *f(void) { return &(static int){77}; }
int main(void) {
  int *p = f();
  *p += 1;
  int *q = f();
  printf("%d %d\n", *p, *q == *p);
  return 0;
}
