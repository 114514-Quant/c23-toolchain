// FEATURES: libc.wchar.vfwprintf_s libc.wchar.vswprintf_s libc.wchar.vsnwprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.6 vfwprintf_s and K.3.9.2.9 vswprintf_s: va_list forms write the same output as fwprintf_s/swprintf_s */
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
static int vw(FILE *f, const wchar_t *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vfwprintf_s(f, fmt, ap);
  va_end(ap);
  return r;
}
static int vsw(wchar_t *b, rsize_t n, const wchar_t *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vswprintf_s(b, n, fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  FILE *f = fopen("ak_vw.txt", "w");
  wchar_t b[32];
  CHECK(f != NULL, 1);
  CHECK(vw(f, L"%d/%ls", 3, L"v") == 3, 2);
  fclose(f);
  remove("ak_vw.txt");
  CHECK(vsw(b, 32, L"%ls-%d", L"w", 9) == 3, 3);
  CHECK(wcscmp(b, L"w-9") == 0, 4);
  return 0;
}
