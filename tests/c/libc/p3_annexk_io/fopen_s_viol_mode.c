// FEATURES: libc.stdio.fopen_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.1p2 fopen_s runtime constraint: an invalid mode string is a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f = (FILE *)1;
  set_constraint_handler_s(cnt);
  CHECK(fopen_s(&f, "ak_z.txt", "q") != 0, 1);  /* invalid mode */
  CHECK(hits == 1, 2);
  CHECK(f == NULL, 3);
  return 0;
}
