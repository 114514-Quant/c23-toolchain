/* Every standard header of the implementation compiles without a diagnostic under
   -std=gnu17 -pedantic-errors -Wall -Wextra (ELEC-500 MAN120: <stdarg.h> used the C23-only __VA_OPT__
   in every dialect, so any pre-C23 strict build that included it failed). */
// FEATURES: lang.diag.pedantic lang.diag.wall lang.diag.wextra libc.stdarg.va_start
// MODE: compile
// CFLAGS: -std=gnu17 -pedantic-errors -Wall -Wextra
// NODIAG: (error|warning)
// ORACLE: none
#include <assert.h>
#include <complex.h>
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
#include <termios.h>
#include <tgmath.h>
#include <threads.h>
#include <time.h>
#include <uchar.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
int main(void) { return 0; }
