// FEATURES: libc.stdlib.mbstowcs_s libc.stdlib.wcstombs_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.6.5.1 mbstowcs_s: converts from the initial shift state; *retval receives the count including the terminating null (p3) */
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
  wchar_t w[16];
  size_t retval;
  const char *src = "hi";
  CHECK(mbstowcs_s(&retval, w, 16, "hi", 16) == 0, 1);
  CHECK(retval == 2 && w[0] == L'h' && w[1] == L'i' && w[2] == L'\0', 2);
  /* count-only: dst == NULL */
  CHECK(mbstowcs_s(&retval, NULL, 0, "hi", 16) == 0, 3);
  CHECK(retval == 2, 4);
  /* truncation: not enough room is a violation */
  set_constraint_handler_s(cnt);
  CHECK(mbstowcs_s(&retval, w, 2, "hi", 16) != 0, 5);
  CHECK(hits == 1, 6);
  hits = 0;
  /* wcstombs_s round trip */
  CHECK(wcstombs_s(&retval, (char *)w, sizeof w, L"ok", 16) == 0, 7);
  CHECK(retval == 2 && ((char *)w)[0] == 'o' && ((char *)w)[1] == 'k', 8);
  return 0;
}
