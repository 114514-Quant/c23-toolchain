// FEATURES: lang.decl.static-assert
// C23 6.7.12: C23 spells the keyword static_assert; _Static_assert remains available.
// The message-less form is also new in C23.
// ORACLE: any
#include <stdio.h>
static_assert(1, "c23 keyword");
static_assert(2 > 1);
int main(void) {
  printf("c23 keyword ok\n");
  return 0;
}
