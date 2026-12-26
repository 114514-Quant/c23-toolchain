// FEATURES: libc.stdio.tmpfile_s
// MODE: run
// ORACLE: none
/* K.3.5.1.1p2 tmpfile_s runtime constraint: a null streamptr is a violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f;
  set_constraint_handler_s(cnt);
  CHECK(tmpfile_s(NULL) != 0, 1);  /* null streamptr: violation */
  CHECK(tmpfile_s(&f) == 0, 2);    /* normal case still works */
  CHECK(f != NULL, 3);
  CHECK(fclose(f) == 0, 4);
  return 0;
}
