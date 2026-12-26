// FEATURES: lang.std.nonproto-decl lang.std.knr-def lang.decl.linkage-multi-tu lang.prog.real-c11
// CFLAGS: -std=c11
// ORACLE: any
// Definitions live in another translation unit; this one sees only
// non-prototype declarations.
// FILES: aux/t02_impl.c
#include <stdio.h>
int get_val();
void bump();
int twice();
int main(void) {
  printf("%d\n", get_val());
  bump();
  printf("%d\n", get_val());
  printf("%d\n", twice(21));
  return 0;
}

