// FEATURES: libc.stdio.tmpfile_s libc.stdio.fputs libc.stdio.fgetc libc.stdio.rewind libc.stdio.fclose
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.1.1 tmpfile_s: creates a temporary binary file and sets *streamptr (p4-p5) */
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
  CHECK(tmpfile_s(&f) == 0 && f != NULL, 1);
  CHECK(fputs("data", f) >= 0, 2);
  rewind(f);
  CHECK(fgetc(f) == 'd', 3);
  fclose(f);
  return 0;
}
