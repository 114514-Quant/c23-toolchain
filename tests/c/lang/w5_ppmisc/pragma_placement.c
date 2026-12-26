// FEATURES: pp.pragma
// ORACLE: any
// C23 6.10.9p1: a pragma directive may appear anywhere a preprocessing
// directive can, including at file scope and between statements in a block.
#include <stdio.h>
#pragma file_scope_pragma
int main(void) {
  int a = 1;
#pragma block_scope_pragma
  a = a + 1;
  printf("%d\n", a);
  return 0;
}
