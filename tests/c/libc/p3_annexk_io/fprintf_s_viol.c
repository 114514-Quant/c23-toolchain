// FEATURES: libc.stdio.fprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.2p2 fprintf_s runtime-constraint violations: %n in the format and a null format are violations; the handler is called and nothing is written */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f;
  CHECK(fopen_s(&f, "ak_fv.txt", "w") == 0, 1);
  set_constraint_handler_s(cnt);
  CHECK(fprintf_s(f, "%nb") < 0, 2);  /* %n in format: violation (K.3.5.3.2p2) */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(fprintf_s(f, NULL) < 0, 4);  /* null format: violation */
  CHECK(hits == 1, 5);
  fclose(f);
  CHECK(remove("ak_fv.txt") == 0, 6);
  return 0;
}
