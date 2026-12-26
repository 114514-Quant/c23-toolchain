// FEATURES: libc.wchar.swprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.4 swprintf_s: writes wide formatted output plus a null terminator */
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
  wchar_t b[32];
  CHECK(swprintf_s(b, 32, L"%d-%ls", 7, L"hi") == 4, 1);
  CHECK(wcscmp(b, L"7-hi") == 0, 2);
  return 0;
}
