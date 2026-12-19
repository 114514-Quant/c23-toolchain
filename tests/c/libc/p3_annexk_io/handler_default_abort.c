// FEATURES: libc.stdio.fopen_s
// MODE: run
// EXIT: -6
// ORACLE: none
/* K.3.6.1.2 abort_handler_s: the default handler writes a message and calls abort (p3) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f;
  /* default handler aborts: never returns */
  fopen_s(&f, NULL, "r");
  return 0;
}
