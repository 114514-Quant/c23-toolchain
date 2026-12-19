// FEATURES: libc.wchar.fwprintf_s libc.wchar.vfwprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.1p2 fwprintf_s / K.3.9.2.13p2 wprintf_s runtime constraints: %n in the format is a violation */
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
  int r = fopen_s(&f, "ak_wn.txt", "w");
  CHECK(r == 0, 1);
  set_constraint_handler_s(cnt);
  CHECK(fwprintf_s(f, L"a%lnb", 0) < 0, 2);  /* %ln: violation */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(wprintf_s(L"a%nb") < 0, 4);  /* %n: violation */
  CHECK(hits == 1, 5);
  fclose(f);
  remove("ak_wn.txt");
  return 0;
}
