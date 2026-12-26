// FEATURES: libc.math.sqrt libc.pthread.pthread_create
// CFLAGS: -lm -lpthread -lrt -ldl
// Build lines written for glibc pass -lm/-lpthread/-lrt/-ldl; the sysroot provides empty archives of those
// names (their contents live in libc.a), so the link succeeds (FIX-P2-MAN41).
#include <math.h>
#include <pthread.h>
#include <stdio.h>

static void *worker(void *p) { *(double *)p = sqrt(2.0); return 0; }

int main(void) {
  pthread_t t;
  double d = 0;
  if (pthread_create(&t, 0, worker, &d) != 0) return 1;
  if (pthread_join(t, 0) != 0) return 2;
  printf("%ld\n", (long)(d * 1000000.0));
  return 0;
}
