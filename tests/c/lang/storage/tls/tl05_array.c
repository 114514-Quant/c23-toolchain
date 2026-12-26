// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
_Thread_local int arr[3];
int main(void) {
  printf("%d %d %d\n", arr[0], arr[1], arr[2]);
  arr[1] = 5;
  printf("%d\n", arr[1]);
  return 0;
}
