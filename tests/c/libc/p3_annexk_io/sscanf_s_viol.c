// FEATURES: libc.stdio.sscanf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.8p2 sscanf_s runtime constraints: null receiving pointer, null input string, and null format are violations */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  int d;
  char b[8];
  set_constraint_handler_s(cnt);
  CHECK(sscanf_s("42", "%d", NULL) == EOF, 1);  /* null receiving pointer */
  CHECK(hits == 1, 2);
  hits = 0;
  CHECK(sscanf_s(NULL, "%d", &d) == EOF, 3);  /* null input string */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(sscanf_s("42", NULL, &d) == EOF, 5);  /* null format */
  CHECK(hits == 1, 6);
  return 0;
}
