// FEATURES: libc.wchar.wcrtomb_s libc.wchar.wcrtomb libc.wchar.mbrlen
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.4.1.2 wcrtomb_s: *retval receives the number of bytes stored; a null wide character stores one null byte; s == NULL with smax == 0 is a length query */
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
  size_t retval;
  mbstate_t ps;
  memset(&ps, 0, sizeof ps);
  CHECK(wcrtomb_s(&retval, b, sizeof b, L'A', &ps) == 0, 1);
  CHECK(retval == 1 && b[0] == 'A', 2);
  /* null wide character: stores a null and returns 1 */
  memset(&ps, 0, sizeof ps);
  CHECK(wcrtomb_s(&retval, b, sizeof b, L'\0', &ps) == 0, 3);
  CHECK(retval == 1 && b[0] == '\0', 4);
  /* length query: s == NULL */
  memset(&ps, 0, sizeof ps);
  CHECK(wcrtomb_s(&retval, NULL, 0, L'A', &ps) == 0, 5);
  CHECK(retval == 1, 6);
  return 0;
}
