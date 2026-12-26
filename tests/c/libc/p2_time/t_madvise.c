#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.madvise libc.sys_mman.MADV_DONTNEED
#include <errno.h>
#include <sys/mman.h>
#include <stdio.h>

/* madvise accepts the advice values on a valid range; MADV_DONTNEED resets an
 * anonymous private mapping to zero-filled pages; a partially unmapped range
 * fails with ENOMEM. */
int main(void) {
  unsigned char *q;
  void *p;
  p = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 1;
  q = (unsigned char *) p;
  q[0] = 0xAB;
  q[4096] = 0xCD;
  if (madvise(p, 8192, MADV_NORMAL) != 0) return 2;
  if (madvise(p, 8192, MADV_RANDOM) != 0) return 3;
  if (madvise(p, 8192, MADV_SEQUENTIAL) != 0) return 4;
  if (madvise(p, 8192, MADV_WILLNEED) != 0) return 5;
  if (madvise(p, 8192, MADV_DONTNEED) != 0) return 6;
  if (q[0] != 0 || q[4096] != 0) return 7;   /* zero-filled again */
  /* A range that is not fully mapped fails with ENOMEM: unmap the third
   * page of a fresh three-page mapping, then advise across the hole. */
  void *h = mmap(0, 3 * 4096, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (h == MAP_FAILED) return 8;
  if (munmap((char *)h + 8192, 4096) != 0) return 9;
  if (madvise((char *)h + 4096, 2 * 4096, MADV_NORMAL) == 0) return 10;
  if (errno != ENOMEM) return 11;
  if (munmap(h, 2 * 4096) != 0) return 12;
  if (munmap(p, 8192) != 0) return 13;
  printf("ok\n");
  return 0;
}
