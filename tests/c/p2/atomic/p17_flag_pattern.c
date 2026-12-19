// FEATURES: lang.atomic.builtins
// MODE: run
// A spin-lock style pattern: test_and_set + clear with fences.
#include <stdio.h>
_Atomic int lock = 0;
int data = 0;
int main(void) {
  while (__atomic_test_and_set(&lock, 5))
    ;
  data = 41;
  __atomic_clear(&lock, 5);
  __atomic_thread_fence(3);
  printf("%d %d\n", data, lock);
  return 0;
}
