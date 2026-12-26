// FEATURES: libc.unistd.symlink libc.unistd.symlinkat libc.unistd.readlink libc.unistd.readlinkat libc.unistd.unlink
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
  unlink("t14.link");
  if (symlink("t14.target", "t14.link") != 0) return 1;
  char b[64];
  memset(b, 0, sizeof(b));
  ssize_t n = readlink("t14.link", b, sizeof(b) - 1);
  if (n != 10 || memcmp(b, "t14.target", 10) != 0) return 2;
  char c[64];
  memset(c, 0, sizeof(c));
  n = readlinkat((-100), "t14.link", c, sizeof(c) - 1);
  if (n != 10 || memcmp(c, "t14.target", 10) != 0) return 3;
  if (symlinkat("t14.other", (-100), "t14.l2") != 0) return 4;
  char d[64];
  memset(d, 0, sizeof(d));
  n = readlink("t14.l2", d, sizeof(d) - 1);
  if (n != 9 || memcmp(d, "t14.other", 9) != 0) return 5;
  unlink("t14.link"); unlink("t14.l2");
  return 0;
}
