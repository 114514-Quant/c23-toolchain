// FEATURES: libc.signal.signal libc.signal.SIGABRT libc.stdlib.abort
// MODE: run
// EXIT: -6
// ORACLE: any
// (phase 2, ELEC-500: abort() terminates by SIGABRT like glibc; the runner reports a signal death as -6)
#include <stdlib.h>
#include <signal.h>

/* a SIGABRT handler that returns does not stop abort(): the process still
   terminates with the abort status (C23 7.22.4.1p3-4). */
static void handler(int sig) { (void)sig; }

int main(void) {
    if (signal(SIGABRT, handler) == SIG_ERR) return 1;
    abort();
    return 1;                       /* not reached */
}
