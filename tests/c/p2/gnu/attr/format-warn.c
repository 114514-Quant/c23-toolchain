// FEATURES: lang.gnu.attr-format lang.diag.format
// MODE: compile
// CFLAGS: -Wall
// DIAG: format '%d' expects argument of type 'int', but argument 2 has type
#include <stdio.h>
__attribute__((format(printf, 1, 2))) int mylog(const char *fmt, ...);
int main(void) { mylog("n=%d\n", 1.5); return 0; }
