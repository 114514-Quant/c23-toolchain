// FEATURES: libc.signal.SIGABRT libc.signal.SIGFPE libc.signal.SIGILL libc.signal.SIGINT libc.signal.SIGSEGV libc.signal.SIGTERM
// MODE: run
// EXIT: 0
#include <signal.h>

/* the six C standard signals exist, are positive and pairwise distinct */
static int sigs[6] = { SIGABRT, SIGFPE, SIGILL, SIGINT, SIGSEGV, SIGTERM };

int main(void) {
    int i, j;
    for (i = 0; i < 6; i++) {
        if (sigs[i] <= 0) return 10 + i;
        for (j = i + 1; j < 6; j++)
            if (sigs[i] == sigs[j]) return 20 + i;
    }
    return 0;
}
