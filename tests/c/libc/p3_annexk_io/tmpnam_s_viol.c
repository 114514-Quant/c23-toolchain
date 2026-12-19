// FEATURES: libc.stdio.tmpnam_s
// MODE: run
// ORACLE: none
/* K.3.5.1.2p2 tmpnam_s runtime constraints: null s, maxsize == 0, maxsize > RSIZE_MAX and a generated name that does not fit are violations; s[0] is set to '\0' */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[L_tmpnam + 8];
  char small[2];
  set_constraint_handler_s(cnt);
  CHECK(tmpnam_s(NULL, sizeof b) != 0, 1);  /* null s: violation */
  CHECK(tmpnam_s(b, (rsize_t)0) != 0, 2);   /* maxsize == 0: violation */
  CHECK(tmpnam_s(b, (rsize_t)RSIZE_MAX + 1) != 0, 3);  /* maxsize > RSIZE_MAX */
  CHECK(hits == 3, 4);
  hits = 0;
  CHECK(tmpnam_s(small, (rsize_t)sizeof small) != 0, 5);  /* name does not fit */
  CHECK(small[0] == '\0', 6);
  CHECK(hits == 1, 7);
  hits = 0;
  CHECK(tmpnam_s(b, (rsize_t)sizeof b) == 0, 8);  /* normal case */
  CHECK(b[0] != '\0', 9);
  CHECK(hits == 0, 10);
  return 0;
}
