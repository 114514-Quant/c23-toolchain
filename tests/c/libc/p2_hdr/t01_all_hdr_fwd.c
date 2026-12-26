// FEATURES: libc.sys_types.id_t libc.sys_wait.WEXITSTATUS
// MODE: run
// EXIT: 0
// ORACLE: none
// (includes every header of this implementation; gcc 13 has no <stdckdint.h>)
// PH2-FIX-HDR-SMALL: all 53 public headers in one translation unit, forward
// (sorted) include order, default dialect.  Before the fix the id_t typedefs
// of <sys/wait.h> (int) and <sys/types.h> (unsigned int) clashed in any
// order.  The include list is generated from `find include -name '*.h'
// ! -path 'include/bits/*' | sort`.
#include <assert.h>
/* <complex.h> is refused by this libc on purpose (__STDC_NO_COMPLEX__,
 * docs/DESIGN.md §2); include it only where the compiler supports
 * complex types, so the combined TU compiles everywhere. */
#ifndef __STDC_NO_COMPLEX__
#include <complex.h>
#endif
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fenv.h>
#include <float.h>
#include <getopt.h>
#include <inttypes.h>
#include <iso646.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <pwd.h>
#include <sched.h>
#include <semaphore.h>
#include <setjmp.h>
#include <signal.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdbit.h>
#include <stdbool.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <termios.h>
#include <tgmath.h>
#include <threads.h>
#include <time.h>
#include <uchar.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#include "aux/hdr_checks.h"

int main(void) {
    return hdr_checks();
}
