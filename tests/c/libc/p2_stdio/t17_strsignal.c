// FEATURES: libc.string_posix.strsignal
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <signal.h>
#include <string.h>

static int check(int sig, const char *want) {
    char *s = strsignal(sig);
    if (s == NULL) return 1;
    if (strcmp(s, want) != 0) return 2;
    return 0;
}

int main(void) {
    if (check(SIGHUP, "Hangup")) return 1;
    if (check(SIGINT, "Interrupt")) return 2;
    if (check(SIGQUIT, "Quit")) return 3;
    if (check(SIGILL, "Illegal instruction")) return 4;
    if (check(SIGABRT, "Aborted")) return 5;
    if (check(SIGKILL, "Killed")) return 6;
    if (check(SIGSEGV, "Segmentation fault")) return 7;
    if (check(SIGPIPE, "Broken pipe")) return 8;
    if (check(SIGALRM, "Alarm clock")) return 9;
    if (check(SIGTERM, "Terminated")) return 10;
    if (check(SIGCHLD, "Child exited")) return 11;
    if (check(SIGFPE, "Floating point exception")) return 12;
    if (check(SIGUSR1, "User defined signal 1")) return 13;
    if (check(SIGUSR2, "User defined signal 2")) return 14;
    if (check(SIGCONT, "Continued")) return 15;
    if (check(SIGSTOP, "Stopped (signal)")) return 16;
    if (check(SIGTSTP, "Stopped")) return 17;
    /* unknown signal: non-null, non-empty */
    char *s = strsignal(63);
    if (s == NULL) return 18;
    if (s[0] == '\0') return 19;
    return 0;
}
