// FEATURES: libc.stdio.scanf_s
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_scan.txt
/* K.3.5.3.5 scanf_s: equivalent to fscanf_s with stdin interposed (p4); c/s/[ take a (pointer, rsize_t) pair (K.3.5.3.3p4) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  int d = 0;
  char b[16] = {0};
  CHECK(scanf_s("%d %s", &d, b, (rsize_t)sizeof b) == 2, 1);
  CHECK(d == 42 && strcmp(b, "ok") == 0, 2);
  return 0;
}
