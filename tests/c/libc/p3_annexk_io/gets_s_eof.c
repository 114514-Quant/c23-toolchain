// FEATURES: libc.stdio.gets_s
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_empty.txt
/* K.3.5.4.1p5 gets_s: EOF before any characters read sets s[0] to '\0' and returns NULL */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[8] = "keep";
  CHECK(gets_s(b, sizeof b) == NULL, 1);  /* EOF with no characters */
  CHECK(hits == 0, 2);
  CHECK(b[0] == '\0', 3);
  return 0;
}
