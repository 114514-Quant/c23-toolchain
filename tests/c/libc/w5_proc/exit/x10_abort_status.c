// FEATURES: libc.stdlib.abort
// MODE: run
// EXIT: -6
// ORACLE: any
// (phase 2, ELEC-500: abort() terminates by SIGABRT like glibc; the runner reports a signal death as -6)
#include <stdlib.h>

/* abort() terminates the process abnormally by SIGABRT (C23 7.22.4.1p3-4). */
int main(void) {
    abort();
    return 1;                       /* not reached */
}
