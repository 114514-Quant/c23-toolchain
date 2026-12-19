// FEATURES: libc.wchar.fwscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.2.2p2 fwscanf_s runtime constraints: a null receiving pointer and a null format are violations */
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
  int d;
  wchar_t w[8];
  f = fopen("ak_wfv.txt", "w");
  fputws(L"42 ok", f);
  fclose(f);
  f = fopen("ak_wfv.txt", "r");
  set_constraint_handler_s(cnt);
  CHECK(fwscanf_s(f, L"%d", NULL) == WEOF, 1);  /* null receiving pointer */
  CHECK(hits == 1, 2);
  hits = 0;
  rewind(f);
  CHECK(fwscanf_s(f, NULL) == EOF, 3);  /* null format */
  CHECK(hits == 1, 4);
  fclose(f);
  remove("ak_wfv.txt");
  return 0;
}
