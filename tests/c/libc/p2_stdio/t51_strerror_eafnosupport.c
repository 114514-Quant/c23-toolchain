// FEATURES: libc.string.strerror libc.string_posix.strerror_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
/* EAFNOSUPPORT (97) got its own errno value back in FIX-P2-MAN14 (it used
 * to collide with EISCONN at 106); strerror() must produce the glibc
 * wording for it, and strerror_r() must agree. */
#define _POSIX_C_SOURCE 200112L /* XSI strerror_r (returns int) */
#include <errno.h>
#include <string.h>

int main(void) {
    if (EAFNOSUPPORT != 97) return 1;
    if (strcmp(strerror(EAFNOSUPPORT),
               "Address family not supported by protocol") != 0) return 2;

    /* the neighbour values keep their own wordings */
    if (strcmp(strerror(EOPNOTSUPP), "Operation not supported") != 0) return 3;
    if (strcmp(strerror(EISCONN), "Transport endpoint is already connected") != 0) return 4;

    char buf[128];
    if (strerror_r(EAFNOSUPPORT, buf, sizeof buf) != 0) return 5;
    if (strcmp(buf, "Address family not supported by protocol") != 0) return 5;
    return 0;
}
