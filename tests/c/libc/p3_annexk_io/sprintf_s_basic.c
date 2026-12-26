// FEATURES: libc.stdio.sprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.7p4 sprintf_s: writes formatted output plus a null terminator */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[32];
  CHECK(sprintf_s(b, sizeof b, "%d-%s", 7, "hi") == 4, 1);
  CHECK(strcmp(b, "7-hi") == 0, 2);
  return 0;
}
