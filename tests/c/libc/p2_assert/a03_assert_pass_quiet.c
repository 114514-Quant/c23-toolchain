// FEATURES: libc.assert.assert libc.unistd.fork libc.unistd.pipe libc.unistd.dup2 libc.unistd.read libc.unistd.write libc.unistd.close libc.unistd._exit libc.sys_wait.waitpid libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS
// MODE: run
// EXIT: 0
// A passing assert() expands to nothing observable: the child runs past it,
// writes a sentinel to the redirected stderr and exits normally -- no
// assertion message may appear.
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int fds[2];
    if (pipe(fds) != 0) return 1;
    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        if (dup2(fds[1], 2) < 0) _exit(90);
        close(fds[0]);
        assert(1 == 1);
        assert(42);
        if (write(fds[1], "clean", 5) != 5) _exit(92);
        _exit(7);
    }
    close(fds[1]);
    char buf[64];
    ssize_t n = read(fds[0], buf, (size_t)sizeof buf - 1);
    close(fds[0]);
    if (n != 5 || memcmp(buf, "clean", 5) != 0) return 3;
    int st;
    if (waitpid(pid, &st, 0) < 0) return 4;
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 7) return 5;
    return 0;
}
