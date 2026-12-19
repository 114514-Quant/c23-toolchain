// FEATURES: lang.stmt.return
// MODE: run
// EXIT: 5
#include <stdio.h>
int main(void) {
  printf("before\n");
  if (1)
    return 5;
  printf("after\n");
  return 0;
}
