// FEATURES: libc.stdio.gets_s
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_long.txt
/* K.3.5.4.1p4-p5 gets_s runtime constraint: a line longer than n-1 characters is a violation; s[0] is set to '\0' and the rest of the line is read and discarded (p3) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[8];
  set_constraint_handler_s(cnt);
  CHECK(gets_s(b, sizeof b) == NULL, 1);  /* line longer than n-1: violation */
  CHECK(hits == 1, 2);
  CHECK(b[0] == '\0', 3);
  return 0;
}
