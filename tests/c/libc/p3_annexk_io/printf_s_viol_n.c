// FEATURES: libc.stdio.printf_s libc.stdio.fprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.4p2 printf_s / K.3.5.3.2p2 fprintf_s runtime constraint: %n in the format is a violation */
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
  int r = fopen_s(&f, "ak_pn.txt", "w");
  CHECK(r == 0, 1);
  set_constraint_handler_s(cnt);
  CHECK(printf_s("a%nb") < 0, 2);  /* %n in format: violation (K.3.5.3.4p2) */
  CHECK(hits == 1, 3);
  hits = 0;
  CHECK(fprintf_s(f, "x%ny") < 0, 4);
  CHECK(hits == 1, 5);
  fclose(f);
  remove("ak_pn.txt");
  return 0;
}
