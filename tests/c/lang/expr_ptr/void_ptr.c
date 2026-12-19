// FEATURES: lang.type.void-ptr
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 0x01020304;
  void *v = &x;
  int *p = v;
  printf("%d\n", *p);
  char *c = v;
  printf("%d\n", (unsigned char)*c);
  printf("%d\n", *(int *)v);
  printf("%d %d\n", v == (void *)&x, (void *)p == v);
  return 0;
}
