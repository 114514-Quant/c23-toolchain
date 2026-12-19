// FEATURES: libc.stdio.printf_s libc.stdio.fprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.3p2 printf_s / K.3.5.3.2p2 fprintf_s runtime constraints: null format, null stream, and a null %s argument are violations */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  set_constraint_handler_s(cnt);
  CHECK(printf_s(NULL) < 0, 1);  /* null format: violation */
  CHECK(hits == 1, 2);
  hits = 0;
  CHECK(fprintf_s(NULL, "x") < 0, 3);  /* null stream: violation */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(printf_s("%s", (char *)NULL) < 0, 5);  /* null %s argument: violation */
  CHECK(hits == 1, 6);
  return 0;
}
