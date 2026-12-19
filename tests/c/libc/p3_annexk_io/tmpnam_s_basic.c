// FEATURES: libc.stdio.tmpnam_s libc.stdio.L_tmpnam_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.1.2 tmpnam_s: generates a name into a buffer of at least L_tmpnam_s; a too-small maxsize is a violation (p2-p3) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[L_tmpnam_s + 8];
  CHECK(tmpnam_s(b, sizeof b) == 0, 1);
  CHECK(b[0] != '\0', 2);
  set_constraint_handler_s(cnt);
  CHECK(tmpnam_s(b, 2) != 0, 3);  /* buffer smaller than L_tmpnam_s */
  CHECK(hits == 1, 4);
  return 0;
}
