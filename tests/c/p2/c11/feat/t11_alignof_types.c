// FEATURES: lang.decl.alignof lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Alignof on complete types (x86-64 LP64 values).
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", (int)_Alignof(char), (int)_Alignof(int),
         (int)_Alignof(long), (int)_Alignof(double));
  return 0;
}

