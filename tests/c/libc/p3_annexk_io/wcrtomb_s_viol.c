// FEATURES: libc.wchar.wcrtomb_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.4.1.2p2 wcrtomb_s runtime constraints: smax == 0 with non-null s, null ps, and null retval are violations; *retval is set to (size_t)-1 and the buffer is untouched */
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
  char b[32] = "z";
  size_t retval;
  mbstate_t ps;
  memset(&ps, 0, sizeof ps);
  set_constraint_handler_s(cnt);
  /* smax == 0 with a non-null buffer: violation, buffer untouched */
  CHECK(wcrtomb_s(&retval, b, 0, L'A', &ps) != 0, 1);
  CHECK(hits == 1, 2);
  CHECK(retval == (size_t)-1, 3);
  CHECK(b[0] == 'z', 4);
  hits = 0;
  CHECK(wcrtomb_s(&retval, b, sizeof b, L'A', NULL) != 0, 5);  /* null ps */
  CHECK(hits == 1, 6);
  hits = 0;
  CHECK(wcrtomb_s(NULL, b, sizeof b, L'A', &ps) != 0, 7);  /* null retval */
  CHECK(hits == 1, 8);
  return 0;
}
