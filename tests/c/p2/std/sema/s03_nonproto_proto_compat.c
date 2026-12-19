// FEATURES: lang.std.nonproto-decl lang.func.prototype-conv lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A declaration with no prototype and a later prototyped definition are
// compatible (C11 6.7.6.3p15); calls after the definition are checked.
#include <stdio.h>
int half();
int half(int x) { return x / 2; }
int main(void) {
  printf("%d\n", half(90));
  return 0;
}
