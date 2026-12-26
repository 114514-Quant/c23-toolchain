// FEATURES: libc.errno.errno libc.errno.ERANGE
// MODE: run
// EXIT: 0
#include <errno.h>
#include <string.h>

/* no library function sets errno to 0 (C23 7.5p3); a successful strlen
   leaves the stored value alone. */
int main(void) {
    errno = ERANGE;
    if (strlen("abcd") != 4) return 1;
    if (errno != ERANGE) return 2;
    return 0;
}
