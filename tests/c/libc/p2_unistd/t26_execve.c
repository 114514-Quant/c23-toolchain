// FEATURES: libc.unistd.execve libc.unistd.fork libc.unistd.pipe libc.unistd.dup2 libc.unistd.read libc.unistd.close libc.unistd._exit libc.unistd.environ
// execve() replaces the child with /bin/sh; output arrives over the pipe.
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>

int main(void) {
  int fds[2];
  if (pipe(fds) != 0) return 1;
  pid_t pid = fork();
  if (pid < 0) return 2;
  if (pid == 0) {
    close(fds[0]);
    dup2(fds[1], STDOUT_FILENO);
    close(fds[1]);
    char *av[] = {"sh", "-c", "echo execve-ok", 0};
    execve("/bin/sh", av, environ);
    _exit(127);
  }
  close(fds[1]);
  char out[64];
  size_t got = 0;
  for (;;) {
    ssize_t n = read(fds[0], out + got, sizeof(out) - 1 - got);
    if (n < 0) return 3;
    if (n == 0) break;
    got += (size_t)n;
    if (got + 1 >= sizeof(out)) break;
  }
  out[got] = 0;
  close(fds[0]);
  if (strcmp(out, "execve-ok\n") != 0) return 4;
  return 0;
}
