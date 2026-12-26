// FEATURES: libc.stdio.fopen_s libc.stdio.fputs libc.stdio.fgetc libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.1 fopen_s: opens the stream and sets *streamptr (K.3.5.2.1p4-p5) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f = (FILE *)1;
  int r = fopen_s(&f, "ak_fopen.txt", "w");
  CHECK(r == 0 && f != NULL, 1);
  CHECK(fputs("hello", f) >= 0, 2);
  CHECK(fclose(f) == 0, 3);
  f = NULL;
  r = fopen_s(&f, "ak_fopen.txt", "r");
  CHECK(r == 0 && f != NULL, 3);
  CHECK(fgetc(f) == 'h', 4);
  fclose(f);
  CHECK(remove("ak_fopen.txt") == 0, 6);
  return 0;
}
