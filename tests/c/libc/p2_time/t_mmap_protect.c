#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.mprotect libc.sys_mman.PROT_NONE libc.sys_mman.PROT_READ libc.sys_mman.PROT_WRITE
#include <errno.h>
#include <sys/mman.h>
#include <stdio.h>

/* mprotect changes the protection of a mapping; a range that is not fully
 * mapped fails with ENOMEM. */
int main(void) {
  unsigned char *q;
  void *p;
  p = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 1;
  q = (unsigned char *) p;
  q[0] = 1;
  q[4096] = 2;
  if (mprotect(p, 4096, PROT_READ) != 0) return 2;
  if (q[0] != 1) return 3;                       /* still readable */
  if (mprotect(p, 4096, PROT_NONE) != 0) return 4;
  if (mprotect(p, 4096, PROT_READ | PROT_WRITE) != 0) return 5;
  q[0] = 3;                                      /* writable again */
  if (q[0] != 3) return 6;
  /* A range that is not fully mapped fails with ENOMEM: unmap the third
   * page of a fresh three-page mapping, then protect across the hole. */
  void *h = mmap(0, 3 * 4096, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (h == MAP_FAILED) return 7;
  if (munmap((char *)h + 8192, 4096) != 0) return 8;
  if (mprotect((char *)h + 4096, 2 * 4096, PROT_READ) == 0) return 9;
  if (errno != ENOMEM) return 10;
  if (munmap(h, 2 * 4096) != 0) return 11;
  if (munmap(p, 8192) != 0) return 12;
  printf("ok\n");
  return 0;
}
