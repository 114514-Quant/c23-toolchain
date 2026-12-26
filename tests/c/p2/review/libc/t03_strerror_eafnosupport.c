/* t03_strerror_eafnosupport.c — PH2-REV-LIBC defect repro (PH2-POSIX-STDIO /
 * PH2-LIBC-MISC-FIX follow-up).
 *
 * Commit 78612e6 fixed errno.h to the Linux x86-64 values
 * (EAFNOSUPPORT = 97, EISCONN = 106, ETIMEDOUT = 110), but the errmap in
 * libc/src/string/strerror.c was never updated: it has no entry for 97, so
 * strerror(97) returns "Unknown error 97".  glibc returns
 * "Address family not supported by protocol".  The stale comments at
 * strerror.c:9-11 and :115 still claim EAFNOSUPPORT shares 106 with EISCONN.
 */
// FEATURES: libc.string.strerror
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    /* EAFNOSUPPORT = 97 */
    if (strcmp(strerror(97), "Address family not supported by protocol") != 0)
        return 1;
    /* EISCONN = 106 (already correct) */
    if (strcmp(strerror(106), "Transport endpoint is already connected") != 0)
        return 2;
    /* ETIMEDOUT = 110 (already correct) */
    if (strcmp(strerror(110), "Connection timed out") != 0)
        return 3;
    return 0;
}
