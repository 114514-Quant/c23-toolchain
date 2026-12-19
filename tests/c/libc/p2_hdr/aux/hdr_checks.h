/* hdr_checks.h — shared body checks for the p2_hdr combined-header tests.
 * Included AFTER all system headers; uses only ISO C plus the POSIX types
 * that <sys/types.h> defines.  Each failure returns a distinct code so the
 * exit status names the broken check. */
#ifndef P2_HDR_CHECKS_H
#define P2_HDR_CHECKS_H

static int hdr_checks(void) {
    /* <sys/types.h> / <sys/wait.h> agree on id_t: unsigned int (glibc). */
    if (_Generic((id_t)0, unsigned int: 0, default: 1))
        return 100;
    if (sizeof(id_t) != sizeof(unsigned int) || sizeof(id_t) != 4)
        return 101;
    if (_Generic((pid_t)0, int: 0, default: 1))
        return 102;
    if (_Generic((uid_t)0, unsigned int: 0, default: 1))
        return 103;
    if (_Generic((gid_t)0, unsigned int: 0, default: 1))
        return 104;
    if (_Generic((ssize_t)0, long: 0, default: 1))
        return 105;
    if (_Generic((off_t)0, long: 0, default: 1))
        return 106;
    if (_Generic((mode_t)0, unsigned int: 0, default: 1))
        return 107;
    if (_Generic((dev_t)0, unsigned long: 0, default: 1))
        return 108;
    if (_Generic((ino_t)0, unsigned long: 0, default: 1))
        return 109;
    if (_Generic((time_t)0, long: 0, default: 1))
        return 110;
    if (_Generic((clock_t)0, long: 0, default: 1))
        return 111;
    /* <sys/wait.h> status macros (Linux/glibc formulas). */
    if (WEXITSTATUS(0x0900) != 9)
        return 120;
    if (WTERMSIG(0x0006) != 6)
        return 121;
    if (!WIFEXITED(0x0900) || WIFEXITED(0x0006))
        return 122;
    if (!WIFSIGNALED(0x0006) || WIFSIGNALED(0x0900))
        return 123;
    if (!WIFSTOPPED(0x067f) || WSTOPSIG(0x067f) != 6)
        return 124;
    if (!WIFCONTINUED(0xffff))
        return 125;
    if ((WNOHANG != 1) || (WUNTRACED != 2) || (WCONTINUED != 8))
        return 126;
    return 0;
}
#endif
