// FEATURES: libc.wchar.vswscanf_s libc.wchar.vwscanf_s libc.wchar.vfwscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_scan.txt
/* K.3.9.2.10 vswscanf_s and K.3.9.2.12 vwscanf_s: va_list forms of the wide formatted input functions */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

#include <stdarg.h>
static int vsws(const wchar_t *s, const wchar_t *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vswscanf_s(s, fmt, ap);
  va_end(ap);
  return r;
}
static int vws(const wchar_t *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vwscanf_s(fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  int d = 0;
  wchar_t w[16] = {0};
  CHECK(vsws(L"7 v", L"%d %ls", &d, w, (rsize_t)16) == 2, 1);
  CHECK(d == 7 && wcscmp(w, L"v") == 0, 2);
  CHECK(vws(L"%d %ls", &d, w, (rsize_t)16) == 2, 3);
  CHECK(d == 42 && wcscmp(w, L"ok") == 0, 4);
  return 0;
}
