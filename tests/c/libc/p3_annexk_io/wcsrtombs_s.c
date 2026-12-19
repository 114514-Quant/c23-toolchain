// FEATURES: libc.wchar.wcsrtombs_s
// MODE: run
// ORACLE: none
/* K.3.9.4.2.3 wcsrtombs_s: restartable wide-to-multibyte conversion; a dst too small is a runtime-constraint violation with *retval = (size_t)-1 and dst[0] = '\0' */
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
  char b[16];
  const wchar_t *src = L"hi";
  const wchar_t *src2 = L"abcdef";
  size_t rv;
  mbstate_t st;
  set_constraint_handler_s(cnt);
  memset(&st, 0, sizeof st);
  CHECK(wcsrtombs_s(&rv, b, (rsize_t)sizeof b, &src, (rsize_t)8, &st) == 0, 1);
  CHECK(rv == 2 && strcmp(b, "hi") == 0, 2);
  CHECK(src == NULL, 3);  /* whole string converted: *src set to NULL */
  /* dst too small: violation, dst[0] = '\0', *retval = (size_t)-1 */
  rv = 0;
  memset(&st, 0, sizeof st);
  src2 = L"abcdef";
  CHECK(wcsrtombs_s(&rv, b, (rsize_t)3, &src2, (rsize_t)3, &st) != 0, 4);
  CHECK(rv == (size_t)-1, 5);
  CHECK(b[0] == '\0', 6);
  CHECK(hits == 1, 7);
  /* NULL retval: violation */
  src2 = L"hi";
  CHECK(wcsrtombs_s(NULL, b, (rsize_t)sizeof b, &src2, (rsize_t)2, &st) != 0, 8);
  CHECK(hits == 2, 9);
  return 0;
}
