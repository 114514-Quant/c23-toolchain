#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.mmap libc.sys_mman.munmap libc.sys_mman.PROT_READ libc.sys_mman.PROT_WRITE libc.sys_mman.MAP_PRIVATE libc.sys_mman.MAP_ANONYMOUS libc.sys_mman.MAP_FAILED
#include <sys/mman.h>
#include <stdio.h>

/* An anonymous private mapping is readable and writable; munmap releases it. */
int main(void) {
  unsigned char *q;
  void *p;
  int i;
  p = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 1;
  q = (unsigned char *) p;
  for (i = 0; i < 4096; i++) q[i] = (unsigned char) i;
  for (i = 0; i < 4096; i++)
    if (q[i] != (unsigned char) i) return 2;
  if (munmap(p, 4096) != 0) return 3;
  printf("ok\n");
  return 0;
}
