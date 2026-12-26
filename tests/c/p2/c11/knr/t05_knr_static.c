// FEATURES: lang.std.knr-def lang.decl.storage-static lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A static function with an old-style definition.
#include <stdio.h>
static int helper(x) int x; { return x + 1; }
int main(void) {
  printf("%d\n", helper(20) + helper(21));
  return 0;
}

