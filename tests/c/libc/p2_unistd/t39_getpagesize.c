// FEATURES: libc.unistd.getpagesize libc.unistd.sysconf
// getpagesize() agrees with sysconf(_SC_PAGESIZE) and is a power of two.
#define _GNU_SOURCE 1
#include <unistd.h>

int main(void) {
  int ps = getpagesize();
  if (ps <= 0) return 1;
  if ((ps & (ps - 1)) != 0) return 2;
  if ((long)ps != sysconf(_SC_PAGESIZE)) return 3;
  return 0;
}
