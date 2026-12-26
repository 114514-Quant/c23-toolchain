// FEATURES: libc.signal.signal libc.signal.raise libc.signal.SIG_ERR libc.errno.errno
// MODE: run
// EXIT: 0
#include <signal.h>
#include <errno.h>

static void handler(int sig) { (void)sig; }

int main(void) {
    errno = 0;
    if (signal(-1, handler) != SIG_ERR) return 1;
    if (errno == 0) return 2;           /* C23 7.14.1.1p6: errno is set */
    if (raise(-1) == 0) return 3;       /* raise reports failure */
    return 0;
}
