// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio.fread
// MODE: run
// EXIT: 0
// TIMEOUT: 60
// ORACLE: any
// 10000 fopen/fclose cycles must not leak descriptors or pool slots: the fd
// count of the process (via /proc/self/fd) is the same before and after, and
// opens keep succeeding throughout.
// CFLAGS: -D_DEFAULT_SOURCE
#include <stdio.h>
#include <dirent.h>

static int count_fds(void) {
  DIR *d = opendir("/proc/self/fd");
  if (d == NULL)
    return -1;
  int n = 0;
  struct dirent *e;
  while ((e = readdir(d)) != NULL)
    n++;
  closedir(d);
  return n;
}

int main(void) {
  int base = count_fds();
  for (int i = 0; i < 10000; i++) {
    FILE *f = fopen("t91.dat", "w");
    if (f == NULL) {
      printf("fopen #%d: FAIL\n", i);
      return 0;
    }
    if (fputs("x", f) == EOF) {
      printf("fputs #%d: FAIL\n", i);
      return 0;
    }
    if (fclose(f) != 0) {
      printf("fclose #%d: FAIL\n", i);
      return 0;
    }
  }
  int after = count_fds();
  int ok = 1;
  if (base >= 0 && after >= 0 && base != after) {
    printf("fd count %d -> %d: FAIL (leak)\n", base, after);
    ok = 0;
  }
  if (ok)
    printf("t91_loop ok\n");
  return 0;
}
