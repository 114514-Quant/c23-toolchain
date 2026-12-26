// FEATURES: libc.stdlib.wctomb_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.6.4.1 wctomb_s runtime constraints: null size and a too-small s are violations */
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
  char b[8];
  int status = 99;
  set_constraint_handler_s(cnt);
  CHECK(wctomb_s(&status, b, 0, L'A') != 0, 1);  /* buffer too small */
  CHECK(hits == 1, 2);
  CHECK(status == 99, 3);  /* violation leaves *status unmodified */
  CHECK(wctomb_s(&status, b, sizeof b, L'A') == 0, 4);
  hits = 0;
  status = 99;
  CHECK(wctomb_s(NULL, b, sizeof b, L'A') != 0, 5);  /* null status */
  CHECK(hits == 1, 6);
  return 0;
}
