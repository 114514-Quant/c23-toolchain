// FEATURES: libc.stdio.vsprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.7p2-p6 vsprintf_s runtime-constraint violations: %n in the format, a null %s argument and an output that does not fit are violations; s[0] is set to '\0' and zero is returned */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vs(char *s, rsize_t n, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsprintf_s(s, n, fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  char b[8];
  set_constraint_handler_s(cnt);
  CHECK(call_vs(b, sizeof b, "%nb") == 0, 1);  /* %n: violation */
  CHECK(hits == 1 && b[0] == '\0', 2);
  hits = 0;
  CHECK(call_vs(b, sizeof b, "%s", (char *)NULL) == 0, 3);  /* null %s argument */
  CHECK(hits == 1 && b[0] == '\0', 4);
  hits = 0;
  CHECK(call_vs(b, 4, "%d-%s", 12345, "abc") == 0, 5);  /* does not fit: violation */
  CHECK(hits == 1 && b[0] == '\0', 6);
  return 0;
}
