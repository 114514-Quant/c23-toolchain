// FEATURES: libc.stdio.sprintf_s
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.7p5 sprintf_s runtime constraint: output that does not fit in n characters is a violation; s[0] is set to null */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  char b[8] = "keep";
  set_constraint_handler_s(cnt);
  CHECK(sprintf_s(b, 3, "%s", "abcd") == 0, 1);  /* does not fit: violation */
  CHECK(hits == 1, 2);
  CHECK(b[0] == '\0', 3);
  return 0;
}
