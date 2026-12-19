// FEATURES: libc.stdio.gets_s
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_line.txt
/* K.3.5.4.1 gets_s: reads at most n-1 characters from stdin and discards the newline (p4) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[16];
  CHECK(gets_s(b, sizeof b) == b, 1);
  CHECK(strcmp(b, "hello") == 0, 2);
  return 0;
}
