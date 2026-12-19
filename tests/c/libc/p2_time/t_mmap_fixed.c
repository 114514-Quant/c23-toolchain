#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.mmap libc.sys_mman.MAP_FIXED
#include <sys/mman.h>
#include <stdio.h>

/* MAP_FIXED maps at exactly the requested address, replacing any mapping
 * already there (fresh anonymous pages read as zero). */
int main(void) {
  unsigned char *q;
  void *p1, *p2;
  p1 = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p1 == MAP_FAILED) return 1;
  q = (unsigned char *) p1;
  q[0] = 5;
  p2 = mmap(p1, 4096, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
  if (p2 != p1) return 2;
  q = (unsigned char *) p2;
  if (q[0] != 0) return 3;   /* old content gone */
  q[0] = 6;
  if (q[0] != 6) return 6;
  if (munmap(p1, 4096) != 0) return 5;
  printf("ok\n");
  return 0;
}
