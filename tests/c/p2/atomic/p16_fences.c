// FEATURES: lang.atomic.builtins
// MODE: run
// Fences compile (mfence) and do not change single-threaded results.
#include <stdio.h>
int main(void) {
  __atomic_thread_fence(5);
  __atomic_signal_fence(3);
  _Atomic int x = 1;
  x += 1;
  __atomic_thread_fence(3);
  printf("%d\n", x);
  return 0;
}
