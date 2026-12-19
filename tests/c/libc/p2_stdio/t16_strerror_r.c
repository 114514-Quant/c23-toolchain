// FEATURES: libc.string_posix.strerror_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
/* XSI strerror_r (returns int): visible with _POSIX_C_SOURCE >= 200112L and
 * no _GNU_SOURCE.  glibc would give the GNU variant (returning char *) if
 * _GNU_SOURCE were defined, so this test deliberately does not define it. */
#define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <string.h>

int main(void) {
    char buf[64];

    if (strerror_r(ENOENT, buf, sizeof buf) != 0) return 1;
    if (strcmp(buf, "No such file or directory") != 0) return 2;

    if (strerror_r(EINVAL, buf, sizeof buf) != 0) return 3;
    if (strcmp(buf, "Invalid argument") != 0) return 4;

    /* buffer too small: XSI variant reports ERANGE */
    if (strerror_r(ENOENT, buf, 4) != ERANGE) return 5;

    /* unknown errnum: glibc's XSI variant reports EINVAL; our libc reports
     * 0 and stores a message either way, so accept both return values. */
    memset(buf, 0, sizeof buf);
    int unk = strerror_r(9999, buf, sizeof buf);
    if (unk != 0 && unk != EINVAL) return 6;
    if (unk == 0 && buf[0] == '\0') return 7;
    return 0;
}
