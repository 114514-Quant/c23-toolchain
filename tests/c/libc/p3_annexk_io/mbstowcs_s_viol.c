// FEATURES: libc.stdlib.mbstowcs_s libc.stdlib.wcstombs_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.6.5.1p2-p3 mbstowcs_s runtime constraints: null retval/src, dstmax rules; a violation sets *retval to (size_t)-1 and dst[0] to 0 */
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
  set_constraint_handler_s(cnt);
  CHECK(mbstowcs_s(&retval, w, 3, "abc", 4) != 0, 1);  /* no room for null */
  CHECK(retval == (size_t)-1, 2);
  CHECK(w[0] == L'\0', 3);
  hits = 0;
  CHECK(mbstowcs_s(&retval, w, 4, NULL, 4) != 0, 4);  /* null src */
  CHECK(hits == 1, 5);
  hits = 0;
  CHECK(mbstowcs_s(&retval, NULL, 4, "abc", 4) != 0, 6);  /* dst == NULL with dstmax != 0 */
  CHECK(retval == (size_t)-1, 7);
  hits = 0;
  CHECK(wcstombs_s(&retval, (char *)w, sizeof w, NULL, 4) != 0, 8);
  CHECK(hits == 1, 9);
  return 0;
}
