// FEATURES: libc.stdio.sscanf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.8p5 sscanf_s: a size argument too small for the receiving object is a matching failure, not a runtime constraint */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[4];
  int d = 0;
  /* receiving object too small for the input (incl. trailing null):
   * matching failure, not a violation (K.3.5.3.8p5) */
  CHECK(sscanf_s("abcd", "%s", b, (rsize_t)sizeof b) == 0, 1);
  CHECK(hits == 0, 2);
  CHECK(sscanf_s("5 x", "%d %s", &d, b, (rsize_t)1) == 1, 3);  /* d assigned, %s fails */
  CHECK(d == 5, 4);
  return 0;
}
