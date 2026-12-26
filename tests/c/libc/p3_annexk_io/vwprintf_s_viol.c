// FEATURES: libc.wchar.vwprintf_s
// MODE: run
// ORACLE: none
/* K.3.9.2.11p2 vwprintf_s runtime-constraint violations: %n in the format and a null format are violations; the handler is called and nothing is written */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdarg.h>
#include <stdlib.h>
#include <wchar.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vw(const wchar_t *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vwprintf_s(fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  set_constraint_handler_s(cnt);
  CHECK(call_vw(L"%nb") < 0, 2);  /* %n in format: violation */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(call_vw(NULL) < 0, 4);  /* null format: violation */
  CHECK(hits == 1, 5);
  return 0;
}
