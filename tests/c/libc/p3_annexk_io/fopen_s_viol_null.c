// FEATURES: libc.stdio.fopen_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.1p2 fopen_s runtime constraints: null streamptr, null mode, and null filename are violations; errno is set and *streamptr is NULL */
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
  CHECK(fopen_s(NULL, "ak_z.txt", "r") != 0, 1);
  CHECK(hits == 1, 2);
  hits = 0;
  CHECK(fopen_s(&f, NULL, "r") != 0, 3);
  CHECK(hits == 1, 4);
  CHECK(f == NULL, 5);
  hits = 0;
  CHECK(fopen_s(&f, "ak_z.txt", NULL) != 0, 6);
  CHECK(hits == 1, 7);
  return 0;
}
