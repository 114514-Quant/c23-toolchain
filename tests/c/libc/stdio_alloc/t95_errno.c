// FEATURES: libc.stdio.fopen libc.stdio.freopen libc.stdio_posix.fdopen
// MODE: run
// EXIT: 0
// TIMEOUT: 20
// ORACLE: any
// Every failure path sets errno to the actual cause (glibc behaviour):
//   fopen invalid mode            -> NULL, EINVAL
//   freopen invalid mode          -> NULL, EINVAL (stream is closed)
//   fdopen invalid fd             -> NULL, EBADF
//   fdopen mode contradicts fd    -> NULL, EINVAL (checked via F_GETFL)
// CFLAGS: -D_DEFAULT_SOURCE
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

int main(void) {
  int bad = 0;

  { /* fixture file */
    FILE *f = fopen("t95.txt", "w");
    if (f == NULL) {
      printf("setup: FAIL\n");
      return 1;
    }
    fputs("x", f);
    fclose(f);
  }

  errno = 0;
  if (fopen("t95.txt", "q") != NULL || errno != EINVAL) {
    printf("fopen bad mode: FAIL (want NULL+EINVAL, errno=%d)\n", errno);
    bad = 1;
  }
  errno = 0;
  if (fdopen(-1, "r") != NULL || errno != EBADF) {
    printf("fdopen(-1): FAIL (want NULL+EBADF, errno=%d)\n", errno);
    bad = 1;
  }
  FILE *rd = fopen("t95.txt", "r"); /* exists, read-only */
  if (rd == NULL) {
    printf("setup fopen: FAIL\n");
    return 1;
  }
  errno = 0;
  if (fdopen(fileno(rd), "w") != NULL || errno != EINVAL) {
    printf("fdopen mode mismatch: FAIL (want NULL+EINVAL, errno=%d)\n", errno);
    bad = 1;
  }
  errno = 0;
  if (freopen("t95.txt", "bad", rd) != NULL || errno != EINVAL) {
    printf("freopen bad mode: FAIL (want NULL+EINVAL, errno=%d)\n", errno);
    bad = 1;
  }
  /* rd is closed by the failed freopen; opening a fresh stream must work */
  FILE *f2 = fopen("t95.txt", "r");
  if (f2 == NULL) {
    printf("fopen after failed freopen: FAIL\n");
    bad = 1;
  } else {
    fclose(f2);
  }
  fclose(rd);
  if (!bad)
    printf("t95_errno ok\n");
  return bad;
}
