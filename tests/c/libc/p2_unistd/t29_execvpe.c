// FEATURES: libc.unistd.execvpe libc.unistd.fork libc.unistd.pipe libc.unistd.dup2 libc.unistd.read libc.unistd.close libc.unistd._exit
// execvpe() searches PATH from the given envp and passes that environment on.
#define _GNU_SOURCE 1
#include <unistd.h>
#include <string.h>
#include <string.h>

int main(void) {
  int fds[2];
  if (pipe(fds) != 0) return 1;
  pid_t pid = fork();
  if (pid < 0) return 2;
  if (pid == 0) {
    close(fds[0]);
    dup2(fds[1], STDOUT_FILENO);
    close(fds[1]);
    char *av[] = {"sh", "-c", "echo $MARKER", 0};
    char *ev[] = {"PATH=/usr/bin:/bin", "MARKER=execvpe", 0};
    execvpe("sh", av, ev);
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
  if (strcmp(out, "execvpe\n") != 0) return 4;
  return 0;
}
