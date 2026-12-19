// FEATURES: libc.unistd.isatty libc.unistd.ttyname
// isatty() is false for a bad descriptor; ttyname() then fails with NULL.
#define _GNU_SOURCE 1
#include <unistd.h>
#include <errno.h>

int main(void) {
  errno = 0;
  if (isatty(-1) != 0) return 1;
  if (errno != EBADF) return 2;
  if (ttyname(-1) != 0) return 3;
  /* if the harness gives us a terminal, ttyname must name it */
  if (isatty(0)) {
    if (ttyname(0) == 0) return 4;
  }
  return 0;
}
