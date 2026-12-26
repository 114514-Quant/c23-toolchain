// FEATURES: libc.wchar.vswprintf_s
// MODE: run
// ORACLE: none
/* K.3.3.7.2p2-p6 vswprintf_s runtime-constraint violations: a result that does not fit, %n in the format and a null format are violations; s[0] is set to the null wide character */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdarg.h>
#include <stdlib.h>
#include <wchar.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

static int call_vws(wchar_t *s, rsize_t n, const wchar_t *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vswprintf_s(s, n, fmt, ap);
  va_end(ap);
  return r;
}

int main(void) {
  wchar_t b[32];
  set_constraint_handler_s(cnt);
  CHECK(call_vws(b, 32, L"%d-%ls", 7, L"hi") == 4, 1);
  CHECK(wcscmp(b, L"7-hi") == 0, 2);
  hits = 0;
  CHECK(call_vws(b, 4, L"%ls", L"abcdef") < 0, 3);  /* does not fit: violation */
  CHECK(hits == 1 && b[0] == L'\0', 4);
  hits = 0;
  CHECK(call_vws(b, 32, L"a%lnb", 0) == 0, 5);  /* %n: violation */
  CHECK(hits == 1 && b[0] == L'\0', 6);
  return 0;
}
