// FEATURES: libc.string_posix.strsignal
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <signal.h>
#include <string.h>

int main(void) {
    /* all standard signals give a non-empty name; SIGRTMIN-ish high
     * numbers fall back to the unknown form */
    for (int s = 1; s <= 31; s++) {
        char *m = strsignal(s);
        if (m == NULL || m[0] == '\0') return 1;
    }
    char *m = strsignal(0);
    if (m == NULL) return 2;              /* signal 0: no crash */
    return 0;
}
