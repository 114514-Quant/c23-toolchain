// FEATURES: lang.decl.storage-static lang.func.definition
// Static (internal-linkage) helper functions.
#include <stdio.h>
static int sq(int x) { return x * x; }
static int helper(int x) { return sq(x) + 1; }
int main(void) {
  printf("%d %d\n", sq(4), helper(4));
  printf("%d\n", sq(0) + helper(0));
  return 0;
}
