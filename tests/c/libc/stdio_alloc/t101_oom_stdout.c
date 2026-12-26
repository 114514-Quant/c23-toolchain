// FEATURES: libc.stdio.printf libc.stdio.fputs libc.stdio.fopen libc.errno.errno
// MODE: run
// TIMEOUT: 10
// The program supplies an allocator that refuses every request, so the
// standard streams can never get a buffer: the first write to stdout must
// fall back to unbuffered writes (no hang, no lost output), and fopen must
// fail with ENOMEM and a closed fd instead of leaking or succeeding.
#include <stdio.h>
#include <stddef.h>
#include <errno.h>

void *malloc(size_t n) { (void)n; errno = ENOMEM; return NULL; }
void free(void *p) { (void)p; }
void *calloc(size_t a, size_t b) { (void)a; (void)b; errno = ENOMEM; return NULL; }
void *realloc(void *p, size_t n) { (void)p; (void)n; errno = ENOMEM; return NULL; }

int main(void) {
  printf("hello %d\n", 42);      /* buffer malloc fails -> unbuffered */
  fputs("second line\n", stdout);
  FILE *f = fopen("/etc/hostname", "r");
  int e = errno;                 /* captured before printf can touch it */
  printf("fopen=%s errno=%d\n", f ? "ok" : "NULL", e);
  return 0;
}
