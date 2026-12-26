/* v* family: vsnprintf, vsprintf, vfprintf via a stdarg wrapper */
// FEATURES: libc.stdio.vsnprintf libc.stdio.vsprintf libc.stdio.vfprintf libc.stdio.vprintf
// MODE: run
#include <stdarg.h>
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

static int fmtbuf(char *b, unsigned long n, const char *f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vsnprintf(b, n, f, ap);
  va_end(ap);
  return r;
}

static int fmtbuf2(char *b, const char *f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vsprintf(b, f, ap);
  va_end(ap);
  return r;
}

static int fmtn(FILE *s, const char *f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vfprintf(s, f, ap);
  va_end(ap);
  return r;
}

int main(void) {
  char b[64];
  int r;
  r = fmtbuf(b, sizeof b, "%d/%s/%c", 1, "two", '3');
  if (r != 7 || !eq(b, "1/two/3")) return 1;
  r = fmtbuf(b, 4, "%d", 12345);
  if (r != 5 || !eq(b, "123")) return 2;
  r = fmtbuf2(b, "%x-%s", 255, "ok");
  if (r != 5 || !eq(b, "ff-ok")) return 3;
  r = fmtn(stdout, "");
  if (r != 0) return 4;
  return 0;
}
