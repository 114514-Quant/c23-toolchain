// FEATURES: lang.atomic.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  _Atomic int lock = 0;
  _Bool got = __atomic_test_and_set(&lock, 5);
  _Bool got2 = __atomic_test_and_set(&lock, 5);
  __atomic_clear(&lock, 5);
  printf("%d %d %d\n", got, got2, lock);
  return 0;
}
