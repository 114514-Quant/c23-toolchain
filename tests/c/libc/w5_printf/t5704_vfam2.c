/* C23 7.21.6.1: vfprintf/vsnprintf family */
// FEATURES: libc.stdio.vfprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}

static int fmt1(char *b, unsigned n, const char *f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vsnprintf(b, n, f, ap);
  va_end(ap);
  return r;
}

static int fmt2(const char *f, ...) {
  va_list ap;
  int r;
  va_start(ap, f);
  r = vprintf(f, ap);
  va_end(ap);
  return r;
}

int main(void) {
  char b[32];
  int r;
  r = fmt1(b, sizeof b, "%d/%s", 12, "ab");
  if (r != 5 || !eq(b, "12/ab")) return 1;
  r = fmt1(b, sizeof b, "%c", 'Q');
  if (r != 1 || !eq(b, "Q")) return 2;
  r = fmt2("v%d\n", 7);
  if (r != 3) return 3;
  return 0;
}
