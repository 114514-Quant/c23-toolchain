// FEATURES: libc.stdio.vsscanf libc.stdio.sscanf
/* vsscanf / vfscanf entry points */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
static int scan2(const char *s, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsscanf(s, fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  int a = 0, b = 0;
  char buf[16];
  if (scan2("10 20", "%d %d", &a, &b) != 2 || a != 10 || b != 20) return 1;
  if (scan2("x", "%d", &a) != 0) return 2;
  if (scan2("", "%d", &a) != EOF) return 3;
  if (scan2("hi", "%3s", buf) != 1 || strcmp(buf, "hi") != 0) return 4;
  return 0;
}
