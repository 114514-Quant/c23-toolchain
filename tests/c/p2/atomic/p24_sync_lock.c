// FEATURES: lang.atomic.builtins
#include <stdio.h>
int main(void) {
  int lock = 0;
  int got = __sync_lock_test_and_set(&lock, 1);
  __sync_synchronize();
  printf("%d %d\n", got, lock);
  return 0;
}
