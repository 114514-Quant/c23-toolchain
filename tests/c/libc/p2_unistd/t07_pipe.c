// FEATURES: libc.unistd.pipe libc.unistd.write libc.unistd.read libc.unistd.close
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
  int fds[2];
  if (pipe(fds) != 0) return 1;
  if (fds[0] < 0 || fds[1] < 0 || fds[0] == fds[1]) return 2;
  if (write(fds[1], "ping", 4) != 4) return 3;
  if (close(fds[1]) != 0) return 4;
  char b[8];
  memset(b, 0, sizeof(b));
  ssize_t n = read(fds[0], b, sizeof(b));
  if (n != 4 || memcmp(b, "ping", 4) != 0) return 5;
  /* writer closed: read must return 0 (EOF) */
  if (read(fds[0], b, 1) != 0) return 6;
  if (close(fds[0]) != 0) return 7;
  return 0;
}
