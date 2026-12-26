// FEATURES: libc.stdlib.system
// MODE: run
// ORACLE: any
// EXIT: 0
#include <stdlib.h>

/* C23 7.22.4.8: system(NULL) is nonzero when a command processor exists (Linux: /bin/sh), and
   a command the processor cannot find yields a nonzero status (phase 2, ELEC-500: system() runs
   /bin/sh; the phase-1 stub returned 0 for everything). */
int main(void) {
    if (system((char *)0) == 0) return 1;
    if (system("W5-PROC-no-such-command-xyz") == 0) return 2;
    return 0;
}
