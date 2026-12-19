// FEATURES: libc.stdio.snprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.6p5-p6 snprintf_s: truncation to n-1 characters plus a null terminator is not a violation */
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
  CHECK(snprintf_s(b, 3, "%s", "abcd") == 4, 1);  /* truncates, no violation */
  CHECK(hits == 0, 2);
  CHECK(strcmp(b, "ab") == 0, 3);
  CHECK(snprintf_s(b, sizeof b, "%d", 5) == 1, 4);
  CHECK(strcmp(b, "5") == 0, 5);
  return 0;
}
