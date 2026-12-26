#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.mmap libc.sys_mman.msync libc.sys_mman.MS_SYNC libc.sys_mman.MS_ASYNC libc.sys_mman.MAP_FAILED
#include <errno.h>
#include <sys/mman.h>
#include <stdio.h>

/* mmap rejects a zero length and flags without MAP_PRIVATE/MAP_SHARED with
 * EINVAL; msync rejects MS_SYNC|MS_ASYNC together and unaligned addresses. */
int main(void) {
  void *p;
  if (mmap(0, 0, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0) != MAP_FAILED)
    return 1;
  if (errno != EINVAL) return 2;
  if (mmap(0, 4096, PROT_READ, MAP_ANONYMOUS, -1, 0) != MAP_FAILED) return 3;
  if (errno != EINVAL) return 4;
  p = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 5;
  if (msync(p, 4096, MS_ASYNC | MS_SYNC) == 0) return 6;
  if (errno != EINVAL) return 7;
  if (msync((char *)p + 1, 4096, MS_SYNC) == 0) return 8;   /* not page aligned */
  if (munmap(p, 4096) != 0) return 9;
  printf("ok\n");
  return 0;
}
