// FEATURES: libc.stdlib.abort libc.signal.SIG_IGN libc.signal.signal
// MODE: run
// EXIT: -6
// ORACLE: any
// (phase 2, ELEC-500: abort() terminates by SIGABRT like glibc; the runner reports a signal death as -6)
#include <stdlib.h>
#include <signal.h>

/* abort() terminates the program even when SIGABRT is ignored
   (C23 7.22.4.1p4). */
int main(void) {
    signal(SIGABRT, SIG_IGN);
    abort();
    return 1;                       /* not reached */
}
