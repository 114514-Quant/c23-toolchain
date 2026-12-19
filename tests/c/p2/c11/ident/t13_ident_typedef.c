// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode lang.decl.typedef
// CFLAGS: -std=c11
// ORACLE: any
// The C23 keyword spellings are usable as typedef names in C11.
#include <stdio.h>
typedef int bool;
typedef int true;
int main(void) {
  bool b = 1;
  true t = 2;
  printf("%d %d\n", b, t);
  return 0;
}

