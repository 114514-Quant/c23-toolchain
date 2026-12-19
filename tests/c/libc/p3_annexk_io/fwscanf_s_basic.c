// FEATURES: libc.wchar.fwscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.2 fwscanf_s: reads wide formatted data from a stream */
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
  int d = 0;
  wchar_t w[16] = {0};
  f = fopen("ak_wfs.txt", "w");
  fputws(L"42 ok", f);
  fclose(f);
  f = fopen("ak_wfs.txt", "r");
  CHECK(fwscanf_s(f, L"%d %ls", &d, w, (rsize_t)16) == 2, 1);
  CHECK(d == 42 && wcscmp(w, L"ok") == 0, 2);
  fclose(f);
  remove("ak_wfs.txt");
  return 0;
}
