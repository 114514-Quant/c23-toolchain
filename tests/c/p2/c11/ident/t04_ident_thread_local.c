// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// thread_local and noreturn are ordinary identifiers in C11.
#include <stdio.h>
int thread_local = 6, noreturn = 7;
int main(void) {
  printf("%d %d\n", thread_local, noreturn);
  return 0;
}

