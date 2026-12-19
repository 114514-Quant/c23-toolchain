// FEATURES: libc.stdio.vsscanf libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
static int scanm(const char *s, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsscanf(s, fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  int a = 0;
  double d = 0.0;
  char str[16] = {0};
  if (scanm("7 2.5 hi", "%d %lf %s", &a, &d, str) != 3) return 1;
  if (a != 7 || d != 2.5 || str[0] != 'h' || str[1] != 'i' || str[2] != 0) return 2;
  /* suppressed conversions through vsscanf */
  if (scanm("1 2 3", "%*d %d", &a) != 1 || a != 2) return 3;
  return 0;
}
