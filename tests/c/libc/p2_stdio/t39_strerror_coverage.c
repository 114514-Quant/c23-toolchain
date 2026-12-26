// FEATURES: libc.string.strerror
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <errno.h>
#include <string.h>

int main(void) {
    /* every errnum 1..133 yields a non-empty message */
    for (int e = 1; e <= 133; e++) {
        const char *m = strerror(e);
        if (m == NULL) return 1;
        if (m[0] == '\0') return 2;
    }
    if (strcmp(strerror(ENOSYS), "Function not implemented") != 0) return 3;
    if (strcmp(strerror(EPIPE), "Broken pipe") != 0) return 4;
    if (strcmp(strerror(EACCES), "Permission denied") != 0) return 5;
    if (strcmp(strerror(ENOMEM), "Cannot allocate memory") != 0) return 6;
    /* unknown errnum */
    const char *u = strerror(9999);
    if (u == NULL || u[0] == '\0') return 7;
    return 0;
}
