// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio.tmpfile
// MODE: run
// EXIT: 0
// TIMEOUT: 30
// ORACLE: any
// The number of concurrently open streams must follow the process fd limit
// (setrlimit here), not a fixed pool of 16.  When the limit is reached,
// fopen/tmpfile fail with errno == EMFILE; closing one stream frees its fd
// and the next open succeeds again.
// CFLAGS: -D_DEFAULT_SOURCE
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>

int main(void) {
  struct rlimit rl = { 64, 64 };
  if (setrlimit(RLIMIT_NOFILE, &rl) != 0) {
    printf("setrlimit: FAIL\n");
    return 0;
  }
  { /* the fixture file all opens below read */
    FILE *f = fopen("t90.dat", "w");
    if (f == NULL) {
      printf("setup: FAIL\n");
      return 0;
    }
    fputs("x", f);
    fclose(f);
  }
  FILE *slots[128];
  int n = 0;
  errno = 0;
  while (n < 100) {
    FILE *f = fopen("t90.dat", "r");
    if (f == NULL)
      break;
    slots[n++] = f;
  }
  int ok = 1;
  if (errno != EMFILE) {
    printf("errno at limit: FAIL (want EMFILE=12, got %d)\n", errno);
    ok = 0;
  }
  if (n < 50) {
    printf("opened under limit 64: FAIL (want >=50, got %d)\n", n);
    ok = 0;
  }
  errno = 0;
  if (tmpfile() != NULL || errno != EMFILE) {
    printf("tmpfile at limit: FAIL (want NULL+EMFILE, errno=%d)\n", errno);
    ok = 0;
  }
  for (int i = 0; i < n; i++)
    fclose(slots[i]);
  if (ok)
    printf("t90_frlimit ok\n");
  return 0;
}
