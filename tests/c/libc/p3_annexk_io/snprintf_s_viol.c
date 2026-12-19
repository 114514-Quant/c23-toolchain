// FEATURES: libc.stdio.snprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.6p2-p3 snprintf_s runtime constraints: null s/format, n == 0 or > RSIZE_MAX, %n in the format, null %s argument; s is set to the null character on a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[8] = "keep";
  set_constraint_handler_s(cnt);
  CHECK(snprintf_s(NULL, 5, "x") < 0, 1);  /* null buffer: violation */
  CHECK(hits == 1, 2);
  hits = 0;
  CHECK(snprintf_s(b, 0, "x") < 0, 3);  /* n == 0: violation */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(snprintf_s(b, sizeof b, "a%nb", 0) < 0, 5);  /* %n: violation */
  CHECK(hits == 1, 6);
  CHECK(b[0] == '\0', 7);
  return 0;
}
