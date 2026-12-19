// FEATURES: libc.wchar.mbsrtowcs_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.4.2.2p2-p3 mbsrtowcs_s runtime constraints: null retval/src/*src/ps, dstmax rules; a violation sets *retval to (size_t)-1 and dst[0] to 0 */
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
  wchar_t w[4];
  size_t retval;
  const char *src = "abc";
  mbstate_t ps;
  memset(&ps, 0, sizeof ps);
  set_constraint_handler_s(cnt);
  CHECK(mbsrtowcs_s(&retval, w, 3, &src, 4, &ps) != 0, 1);  /* no room for null */
  CHECK(retval == (size_t)-1, 2);
  CHECK(w[0] == L'\0', 3);
  hits = 0;
  CHECK(mbsrtowcs_s(&retval, w, 3, NULL, 4, &ps) != 0, 4);  /* null src */
  CHECK(hits == 1, 5);
  hits = 0;
  CHECK(mbsrtowcs_s(&retval, w, 3, &src, 4, NULL) != 0, 5);  /* null ps */
  CHECK(hits == 1, 6);
  return 0;
}
