// FEATURES: lang.diag.warning lang.diag.wextra lang.diag.pedantic
// MODE: compile
// CFLAGS: -std=c23 -pedantic -Wall -Wextra
// NODIAG: warning
// A translation unit that includes every standard header must compile without
// any warning under -Wall -Wextra (-std=c23 -pedantic -Wall -Wextra): no message may name the
// compiler-generated '.Lcl' temporaries of compound literals or the quiet
// comparison builtins, nor unused __x/__y of the math.h helpers.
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

int main(void) {
  return 0;
}
