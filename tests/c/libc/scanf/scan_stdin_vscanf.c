// FEATURES: libc.stdio.vscanf libc.stdio.stdin
// STDIN: scan_stdin_vscanf.stdin
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
static int vscan(const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vscanf(fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  int a = 0, b = 0;
  if (vscan("%d %d", &a, &b) != 2 || a != 3 || b != 4) return 1;
  /* a second call continues from the current stdin position */
  if (vscan("%d", &a) != 1 || a != 5) return 2;
  return 0;
}
