// FEATURES: libc.signal.SIGABRT libc.signal.SIGFPE libc.signal.SIGILL libc.signal.SIGINT libc.signal.SIGSEGV libc.signal.SIGTERM libc.signal.sig_atomic_t
// EXIT: 0
// ORACLE: any
#include <signal.h>

int main(void) {
    /* the six C standard signals exist, are positive and pairwise distinct */
    if (SIGABRT == 0 || SIGFPE == 0 || SIGILL == 0) return 1;
    if (SIGINT == 0 || SIGSEGV == 0 || SIGTERM == 0) return 2;
    if (SIGABRT == SIGFPE || SIGABRT == SIGILL || SIGABRT == SIGINT) return 3;
    if (SIGABRT == SIGSEGV || SIGABRT == SIGTERM) return 4;
    if (SIGFPE == SIGILL || SIGFPE == SIGINT || SIGFPE == SIGSEGV) return 5;
    if (SIGFPE == SIGTERM || SIGILL == SIGINT || SIGILL == SIGSEGV) return 6;
    if (SIGILL == SIGTERM || SIGINT == SIGSEGV || SIGINT == SIGTERM) return 7;
    if (SIGSEGV == SIGTERM) return 8;

    /* sig_atomic_t is a plain integer type able to hold a signal number */
    sig_atomic_t x = SIGTERM;
    if (x != SIGTERM) return 9;
    x = 0;
    if (x != 0) return 10;
    return 0;
}
