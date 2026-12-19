// FEATURES: libc.unistd._exit libc.unistd.fork libc.unistd.pipe libc.unistd.write libc.unistd.read libc.unistd.close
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
  pid_t pid = fork();
  if (pid < 0) return 2;
  if (pid == 0) {
    if (write(fds[1], "E", 1) != 1) _exit(1);
    _exit(0);   /* must not run atexit handlers or return into main */
  }
  char b[2] = {0, 0};
  ssize_t n = read(fds[0], b, 1);
  close(fds[0]); close(fds[1]);
  if (n != 1 || b[0] != 'E') return 3;
  return 0;
}
