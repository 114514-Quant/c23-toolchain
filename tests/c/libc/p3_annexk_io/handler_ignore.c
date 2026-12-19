// FEATURES: libc.stdlib.ignore_handler_s libc.stdlib.set_constraint_handler_s libc.stdio.fopen_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.6.1.3 ignore_handler_s: returns to its caller without action (p2) */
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
  set_constraint_handler_s(ignore_handler_s);
  /* violation is ignored: function returns its error value, no abort */
  CHECK(fopen_s(&f, NULL, "r") != 0, 1);
  CHECK(f == NULL, 2);
  CHECK(hits == 0, 3);  /* ignore_handler_s is not our counter */
  return 0;
}
