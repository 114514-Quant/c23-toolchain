// FEATURES: lang.atomic.lock-free
// MODE: run
#include <stdio.h>
int main(void) {
  _Atomic int x;
  _Atomic long long y;
  _Atomic char c;
  printf("%d %d %d %d\n",
         __atomic_is_lock_free(4, &x),
         __atomic_is_lock_free(8, &y),
         __atomic_always_lock_free(1, &c),
         __atomic_always_lock_free(16, &y));
  return 0;
}
