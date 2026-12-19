// FEATURES: libc.assert.assert libc.unistd.fork libc.unistd.pipe libc.unistd.dup2 libc.unistd.read libc.unistd.write libc.unistd.close libc.unistd._exit libc.signal.SIGABRT libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.stdio.snprintf
// MODE: run
// EXIT: 0
// The line number in the assert message tracks the CALL SITE: the assert
// below sits on line 25 of this file and the message must say so.  Before
// the fix it reported <assert.h>'s own line instead.  The exact wording
// differs between libcs, so only the "<basename>:<line>:" prefix and the
// expression text are checked.
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int fds[2];
    if (pipe(fds) != 0) return 1;
    pid_t pid = fork();
    if (pid < 0) return 2;
    if (pid == 0) {
        if (dup2(fds[1], 2) < 0) _exit(90);
        close(fds[0]);
        assert(2 == 3);             /* the message must name this line */
        _exit(91);                  /* not reached */
    }
    if (close(fds[1]) != 0) return 3;
    /* read to EOF: the message is written in several write() chunks */
    char buf[512];
    ssize_t n = 0, r;
    while ((r = read(fds[0], buf + n, (size_t)(sizeof buf - 1 - n))) > 0)
        n += r;
    close(fds[0]);
    if (n <= 0) return 4;
    buf[n] = '\0';
    int st;
    if (waitpid(pid, &st, 0) != pid) return 5;
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGABRT) return 6;
    const char *base = strrchr(__FILE__, '/');
    base = base == NULL ? __FILE__ : base + 1;
    char want[64];
    snprintf(want, sizeof want, "%s:25:", base);
    if (strstr(buf, want) == NULL) return 7;
    if (strstr(buf, "2 == 3") == NULL) return 8;
    puts("assert line tracks call ok");
    return 0;
}
