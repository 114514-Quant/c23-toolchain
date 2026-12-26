// FEATURES: libc.stdio.vfprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.9p2 vfprintf_s runtime-constraint violations: %n in the format, a null %s argument and a null format are violations; the handler is called and nothing is written */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vf(FILE *f, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vfprintf_s(f, fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  FILE *f;
  CHECK(fopen_s(&f, "ak_vf.txt", "w") == 0, 1);
  set_constraint_handler_s(cnt);
  CHECK(call_vf(f, "%nb") < 0, 2);  /* %n in format: violation */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(call_vf(f, "%s", (char *)NULL) < 0, 4);  /* null %s argument: violation */
  CHECK(hits == 1, 5);
  hits = 0;
  CHECK(call_vf(f, NULL) < 0, 6);  /* null format: violation */
  CHECK(hits == 1, 7);
  fclose(f);
  CHECK(remove("ak_vf.txt") == 0, 8);
  return 0;
}
