#define _GNU_SOURCE 1
// FEATURES: libc.sys_mman.mremap
#include <sys/mman.h>
#include <stdio.h>

/* mremap with MREMAP_MAYMOVE grows a mapping and preserves its contents. */
int main(void) {
  unsigned char *q, *r;
  void *p, *n;
  int i;
  p = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 1;
  q = (unsigned char *) p;
  for (i = 0; i < 4096; i++) q[i] = (unsigned char) (i & 0xFF);
  n = mremap(p, 4096, 8192, MREMAP_MAYMOVE);
  if (n == MAP_FAILED) return 2;
  r = (unsigned char *) n;
  for (i = 0; i < 4096; i++)
    if (r[i] != (unsigned char) (i & 0xFF)) return 3;   /* contents kept */
  r[4096] = 0x5A;                                       /* new area usable */
  if (r[4096] != 0x5A) return 4;
  if (munmap(n, 8192) != 0) return 5;
  printf("ok\n");
  return 0;
}
