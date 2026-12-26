// FEATURES: libc.wchar.wscanf_s
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_scan.txt
/* K.3.9.2.14 wscanf_s: reads wide formatted data from stdin */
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
  int d = 0;
  wchar_t w[16] = {0};
  CHECK(wscanf_s(L"%d %ls", &d, w, (rsize_t)16) == 2, 1);
  CHECK(d == 42 && wcscmp(w, L"ok") == 0, 2);
  return 0;
}
