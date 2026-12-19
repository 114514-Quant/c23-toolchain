#define _GNU_SOURCE 1
// FEATURES: libc.sys_mman.mremap
#include <sys/mman.h>
#include <stdio.h>

/* mremap with MREMAP_FIXED moves a mapping to an exact address (the fifth,
 * variadic argument); the contents move with it. */
int main(void) {
  unsigned char *q;
  void *a, *b, *r;
  a = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (a == MAP_FAILED) return 1;
  q = (unsigned char *) a;
  q[0] = 0x42;
  b = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (b == MAP_FAILED) return 2;
  if (munmap(b, 4096) != 0) return 3;   /* free the target address */
  r = mremap(a, 4096, 4096, MREMAP_MAYMOVE | MREMAP_FIXED, b);
  if (r == MAP_FAILED) return 4;
  if (r != b) return 5;
  q = (unsigned char *) r;
  if (q[0] != 0x42) return 6;           /* contents moved */
  if (munmap(b, 4096) != 0) return 7;
  printf("ok\n");
  return 0;
}
