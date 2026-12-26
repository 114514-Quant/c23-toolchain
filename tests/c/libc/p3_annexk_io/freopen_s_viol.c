// FEATURES: libc.stdio.freopen_s libc.stdio.fopen_s libc.stdio.fclose
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.2p2 freopen_s runtime constraints: null newstreamptr/mode/stream are violations */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f, *r;
  int res;
  res = fopen_s(&f, "ak_frv.txt", "w");
  CHECK(res == 0 && f != NULL, 1);
  set_constraint_handler_s(cnt);
  CHECK(freopen_s(NULL, "ak_frv.txt", "w", f) != 0, 2);
  CHECK(hits == 1, 3);
  hits = 0;
  r = (FILE *)1;
  CHECK(freopen_s(&r, "ak_frv.txt", NULL, f) != 0, 4);
  CHECK(hits == 1, 5);
  CHECK(r == NULL, 6);
  fclose(f);
  remove("ak_frv.txt");
  return 0;
}
