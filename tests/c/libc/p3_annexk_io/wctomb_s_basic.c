// FEATURES: libc.stdlib.wctomb_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.6.4.1 wctomb_s: converts a wide character; *status receives the byte count; s == NULL resets the conversion state */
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
  char b[32];
  int status;
  CHECK(wctomb_s(&status, b, sizeof b, L'A') == 0, 1);
  CHECK(status == 1 && b[0] == 'A', 2);
  CHECK(wctomb_s(&status, NULL, 0, L'A') == 0, 3);  /* no state kept */
  CHECK(status == 0, 4);
  return 0;
}
