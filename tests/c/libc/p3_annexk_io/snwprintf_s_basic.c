// FEATURES: libc.wchar.snwprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.3 snwprintf_s: bounded wide formatted write, truncation is not a violation */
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

int main(void) {
  wchar_t b[8];
  CHECK(snwprintf_s(b, 3, L"%ls", L"abcd") == 4, 1);  /* truncates, no violation */
  CHECK(hits == 0, 2);
  CHECK(wcscmp(b, L"ab") == 0, 3);
  CHECK(snwprintf_s(b, 3, L"%d", 5) == 1, 4);
  CHECK(wcscmp(b, L"5") == 0, 5);
  return 0;
}
