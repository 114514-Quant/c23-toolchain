// FEATURES: libc.stdio_posix.fmemopen
// MODE: run
// fmemopen(NULL, size, "w") allocates the buffer; fclose() must release it.
// 200 x 1 MiB without a free grows the address space by ~200 MB (leak);
// with the free the growth stays small.
// CFLAGS: -D_DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#include <stdio.h>
#include <string.h>

static long vmsize_kb(void) {
  char b[256];
  FILE *f = fopen("/proc/self/status", "r");
  long kb = -1;
  while (f && fgets(b, sizeof b, f))
    if (sscanf(b, "VmSize: %ld", &kb) == 1)
      break;
  return kb;
}

int main(void) {
  long before = vmsize_kb();
  for (int i = 0; i < 200; i++) {
    FILE *m = fmemopen(NULL, 1 << 20, "w");
    if (m == NULL) {
      printf("fmemopen: FAIL\n");
      return 1;
    }
    fputs("x", m);
    fclose(m);
  }
  long after = vmsize_kb();
  if (before >= 0 && after >= 0 && after - before > 20000) {
    printf("VmSize %ld -> %ld kB: FAIL (leak)\n", before, after);
    return 1;
  }
  printf("t96_leak ok\n");
  return 0;
}
