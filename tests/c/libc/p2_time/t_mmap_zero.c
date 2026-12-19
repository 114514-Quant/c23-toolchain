#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_mman.mmap libc.sys_mman.munmap
#include <string.h>
#include <sys/mman.h>
#include <stdio.h>

/* A fresh anonymous mapping reads as all zero bytes. */
int main(void) {
  unsigned char *q;
  void *p;
  int i;
  p = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) return 1;
  q = (unsigned char *) p;
  for (i = 0; i < 8192; i++)
    if (q[i] != 0) return 2;
  if (munmap(p, 8192) != 0) return 3;
  printf("ok\n");
  return 0;
}
