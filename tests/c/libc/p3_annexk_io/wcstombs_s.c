// FEATURES: libc.stdlib.wcstombs_s
// MODE: run
// ORACLE: none
/* K.3.6.5.2 wcstombs_s: converts the wide string to a multibyte string; null retval and null src are runtime-constraint violations */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[16];
  size_t rv;
  set_constraint_handler_s(cnt);
  CHECK(wcstombs_s(&rv, b, (rsize_t)sizeof b, L"hi", (rsize_t)8) == 0, 1);
  CHECK(rv == 2 && strcmp(b, "hi") == 0, 2);
  /* NULL retval: violation; b[0] is set to '\0' (retval is NULL, so *retval is untouched) */
  b[0] = 'x';
  CHECK(wcstombs_s(NULL, b, (rsize_t)sizeof b, L"hi", (rsize_t)8) != 0, 3);
  CHECK(b[0] == '\0', 4);
  CHECK(hits == 1, 5);
  /* NULL src: violation */
  CHECK(wcstombs_s(&rv, b, (rsize_t)sizeof b, NULL, (rsize_t)8) != 0, 6);
  CHECK(hits == 2, 7);
  return 0;
}
