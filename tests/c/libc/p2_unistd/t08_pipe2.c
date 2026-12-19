// FEATURES: libc.unistd.pipe2 libc.unistd.write libc.unistd.read libc.unistd.close
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

#define O_NONBLOCK_ 04000
int main(void) {
  int fds[2];
  if (pipe2(fds, O_NONBLOCK_) != 0) return 1;
  char b[4];
  /* empty pipe, nonblocking read must fail with EAGAIN */
  if (read(fds[0], b, sizeof(b)) != -1 || errno != EAGAIN) return 2;
  if (write(fds[1], "ab", 2) != 2) return 3;
  if (read(fds[0], b, 2) != 2 || b[0] != 'a' || b[1] != 'b') return 4;
  if (close(fds[0]) != 0) return 5;
  if (close(fds[1]) != 0) return 6;
  return 0;
}
