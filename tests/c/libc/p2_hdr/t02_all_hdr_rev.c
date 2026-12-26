// FEATURES: libc.sys_wait.waitpid libc.sys_types.id_t
// MODE: run
// EXIT: 0
// ORACLE: none
// (includes every header of this implementation; gcc 13 has no <stdckdint.h>)
// PH2-FIX-HDR-SMALL: the same 53 public headers in REVERSE order — the
// order that used to fail inside <sys/wait.h> itself (its `typedef int
// id_t` met the earlier `unsigned int` one from <sys/types.h>).
#include <wchar.h>
#include <wctype.h>
#include <unistd.h>
#include <uchar.h>
#include <time.h>
#include <threads.h>
#include <tgmath.h>
#include <termios.h>
#include <sys/wait.h>
#include <sys/utsname.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <sys/resource.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <strings.h>
#include <string.h>
#include <stdnoreturn.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdckdint.h>
#include <stdbool.h>
#include <stdbit.h>
#include <stdatomic.h>
#include <stdarg.h>
#include <stdalign.h>
#include <signal.h>
#include <setjmp.h>
#include <semaphore.h>
#include <sched.h>
#include <pwd.h>
#include <pthread.h>
#include <poll.h>
#include <math.h>
#include <locale.h>
#include <limits.h>
#include <iso646.h>
#include <inttypes.h>
#include <getopt.h>
#include <float.h>
#include <fenv.h>
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <ctype.h>
/* <complex.h> is refused by this libc on purpose (__STDC_NO_COMPLEX__,
 * docs/DESIGN.md §2); include it only where the compiler supports
 * complex types, so the combined TU compiles everywhere. */
#ifndef __STDC_NO_COMPLEX__
#include <complex.h>
#endif
#include <assert.h>
#include "aux/hdr_checks.h"

int main(void) {
    return hdr_checks();
}
