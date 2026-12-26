// FEATURES: libc.wchar.mbsrtowcs_s libc.wchar.wcsrtombs_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.9.4.2.2 mbsrtowcs_s: *retval receives the number of wide characters converted, *src is set to NULL when the whole string was converted (p3-p4) */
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
  mbstate_t ps;
  memset(&ps, 0, sizeof ps);
  CHECK(mbsrtowcs_s(&retval, w, 16, &src, 16, &ps) == 0, 1);
  CHECK(retval == 2 && w[0] == L'h' && w[1] == L'i' && w[2] == L'\0', 2);
  CHECK(src == NULL, 3);  /* whole string converted */
  /* count-only: dst == NULL, *src not modified */
  src = "hi";
  memset(&ps, 0, sizeof ps);
  CHECK(mbsrtowcs_s(&retval, NULL, 0, &src, 16, &ps) == 0, 4);
  CHECK(retval == 2 && src != NULL, 5);
  /* wcsrtombs_s round trip */
  {
    const wchar_t *wsrc = L"ok";
    char b[16];
    memset(&ps, 0, sizeof ps);
    CHECK(wcsrtombs_s(&retval, b, sizeof b, &wsrc, 16, &ps) == 0, 6);
    CHECK(retval == 2 && b[0] == 'o' && b[1] == 'k' && b[2] == '\0', 7);
    CHECK(wsrc == NULL, 8);
  }
  return 0;
}
