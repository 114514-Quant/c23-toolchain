// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>
#include <stdarg.h>

static void vfmt(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
}

int main(void) { vfmt("hi %d\n", 1); return 0; }
