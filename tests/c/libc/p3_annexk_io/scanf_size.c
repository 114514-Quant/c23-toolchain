// FEATURES: libc.stdio.sscanf_s
// MODE: run
// ORACLE: none
/* K.3.5.3.2p4-p5 scanf family: the c, s and [ conversions take a (pointer, rsize_t) pair; a receiving object too small for the field (including the trailing null) is a matching failure, not a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[16], c[4], sb[8];
  set_constraint_handler_s(cnt);
  /* %s with a size-1 receiving object: matching failure, first byte set to '\0' */
  CHECK(sscanf_s("abcdef", "%s", b, (rsize_t)1) == 0, 1);
  CHECK(b[0] == '\0', 2);
  CHECK(hits == 0, 3);  /* matching failure, not a violation */
  /* %s that fits */
  CHECK(sscanf_s("ab cd", "%s", b, (rsize_t)sizeof b) == 1, 4);
  CHECK(strcmp(b, "ab") == 0, 5);
  /* %c with a width exceeding the receiving object */
  CHECK(sscanf_s("xy", "%2c", c, (rsize_t)1) == 0, 6);
  /* %c that fits */
  CHECK(sscanf_s("xy", "%2c", c, (rsize_t)3) == 1, 7);
  /* %[ that does not fit: matching failure, first byte set to '\0' */
  CHECK(sscanf_s("abcdef", "%[a-z]", sb, (rsize_t)2) == 0, 8);
  CHECK(sb[0] == '\0', 9);
  /* %[ that fits */
  CHECK(sscanf_s("abc;", "%[a-z]", sb, (rsize_t)8) == 1, 10);
  CHECK(sb[0] == 'a' && sb[1] == 'b' && sb[2] == 'c' && sb[3] == '\0', 11);
  /* size 0 is a runtime-constraint violation */
  CHECK(sscanf_s("x", "%s", b, (rsize_t)0) == EOF, 12);
  CHECK(hits == 1, 13);
  return 0;
}
