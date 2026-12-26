// FEATURES: lang.decl.flex-array lang.decl.struct
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Buf { int n; char data[]; };

int main(void) {
  struct Buf *b = malloc(sizeof(struct Buf) + 6);
  b->n = 6;
  memcpy(b->data, "hello", 6);
  printf("%d %s\n", b->n, b->data);
  b->data[0] = 'H';
  printf("%s\n", b->data);
  free(b);
  return 0;
}
