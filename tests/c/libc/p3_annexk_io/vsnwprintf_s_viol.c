// FEATURES: libc.wchar.vsnwprintf_s
// MODE: run
// ORACLE: none
#define __STDC_WANT_LIB_EXT1__ 1
/* K.3.9.2.3p2-p6 vsnwprintf_s runtime-constraint violations: %n in the format and a null format are violations; truncation is not a violation */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vn(wchar_t *s, size_t n, const wchar_t *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsnwprintf_s(s, n, fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  wchar_t b[8];
  set_constraint_handler_s(cnt);
  CHECK(call_vn(b, 8, L"%nb") < 0, 2);  /* %n: violation */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(call_vn(b, 8, NULL) < 0, 4);  /* null format: violation */
  CHECK(hits == 1, 5);
  hits = 0;
  CHECK(call_vn(b, 4, L"%ls", L"abcdef") == 6, 6);  /* truncation is not a violation */
  CHECK(hits == 0, 7);
  CHECK(wcscmp(b, L"abc") == 0, 8);
  return 0;
}
