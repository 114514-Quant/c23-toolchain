// FEATURES: lang.type.pointer-conv
// MODE: run
// 6.2.4p2 - an allocated object persists until it is freed
#include <stdio.h>
#include <stdlib.h>
int *make(void) {
  int *p = malloc(sizeof(int));
  if (!p) return 0;
  *p = 7;
  return p;
}
int main(void) {
  int *p = make();
  *p = *p + 1;
  int ok = p != 0 && *p == 8;
  free(p);
  printf("%d\n", ok);
  return ok ? 0 : 1;
}
