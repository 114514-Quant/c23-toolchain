// FEATURES: libc.stdio.sscanf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.2 p5: when %s/%ls/%[/[%l[/c/%lc in the scanf_s family fail to
 * match because the receiving object is too small, the first element of the
 * receiving object is set to '\0' (L'\0' for wide) -- no truncated prefix
 * may be left behind */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[8];
  wchar_t w[8];
  int d = 0;

  /* narrow %s: field longer than the receiving object (incl. null) */
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("abcdefghij", "%s", b, (rsize_t)4) == 0, 1);
  CHECK(b[0] == '\0', 2); /* first element zeroed, no truncated prefix */
  CHECK(hits == 0, 3);

  /* narrow %s with a field width: 5 chars wanted, only 3 fit + null */
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("abcdef", "%5s", b, (rsize_t)4) == 0, 4);
  CHECK(b[0] == '\0', 5);

  /* narrow %[: the set keeps matching past the buffer */
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("abcdef", "%[a-z]", b, (rsize_t)3) == 0, 6);
  CHECK(b[0] == '\0', 7);

  /* narrow %c: 2 chars wanted, buffer holds 1 */
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("xy", "%2c", b, (rsize_t)1) == 0, 8);
  CHECK(b[0] == '\0', 9);

  /* wide %ls: field longer than the receiving object */
  wmemset(w, L'Z', 8);
  CHECK(sscanf_s("abcdefgh", "%ls", w, (rsize_t)4) == 0, 10);
  CHECK(w[0] == L'\0', 11);

  /* wide %lc: 2 wide chars wanted, buffer holds 1 */
  wmemset(w, L'Z', 8);
  CHECK(sscanf_s("ab", "%2lc", w, (rsize_t)1) == 0, 12);
  CHECK(w[0] == L'\0', 13);

  /* a field that exactly fits still succeeds (incl. trailing null) */
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("abc", "%s", b, (rsize_t)4) == 1, 14);
  CHECK(strcmp(b, "abc") == 0, 15);
  wmemset(w, L'Z', 8);
  CHECK(sscanf_s("abc", "%3ls", w, (rsize_t)4) == 1, 16);
  CHECK(wcscmp(w, L"abc") == 0, 17);
  memset(b, 'Z', sizeof b);
  CHECK(sscanf_s("xy", "%2c", b, (rsize_t)2) == 1, 18);
  CHECK(b[0] == 'x' && b[1] == 'y', 19);

  /* earlier assignments survive the overflow matching failure */
  CHECK(sscanf_s("7 abcdefgh", "%d %s", &d, b, (rsize_t)2) == 1, 20);
  CHECK(d == 7 && b[0] == '\0', 21);
  CHECK(hits == 0, 22);
  return 0;
}
