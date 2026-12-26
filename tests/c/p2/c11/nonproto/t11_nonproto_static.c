// FEATURES: lang.std.nonproto-decl lang.decl.storage-static lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A static function may also be declared without a prototype.
#include <stdio.h>
static int helper();
int main(void) {
  printf("%d\n", helper(20));
  return 0;
}
static int helper(int v) { return v + 22; }

