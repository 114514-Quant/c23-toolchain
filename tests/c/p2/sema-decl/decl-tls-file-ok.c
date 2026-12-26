// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
#include <stdio.h>
// File-scope _Thread_local with static storage.
_Thread_local static int t;
int main(void) {
  printf("%d\n", t);
  t = 3;
  printf("%d\n", t);
  return 0;
}
