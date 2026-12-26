// FEATURES: libc.wchar.fwprintf_s libc.wchar.fwscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.1 fwprintf_s: writes wide output to a stream; also covers K.3.9.2.13 wprintf_s and K.3.9.2.2 fwscanf_s round-trip */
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
  FILE *f;
  wchar_t w[16] = {0};
  int r = fopen_s(&f, "ak_w.txt", "w");
  CHECK(r == 0, 1);
  CHECK(fwprintf_s(f, L"%d %ls %lc", 42, L"ok", L'x') == 7, 2);
  fclose(f);
  f = fopen("ak_w.txt", "r");
  CHECK(fwscanf_s(f, L"%d %ls", &r, w, (rsize_t)16) == 2, 3);
  CHECK(r == 42 && wcscmp(w, L"ok") == 0, 4);
  fclose(f);
  remove("ak_w.txt");
  CHECK(wprintf_s(L"42 ok") == 5, 5);
  return 0;
}
