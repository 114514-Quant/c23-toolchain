// FEATURES: libc.stdio.freopen_s libc.stdio.fopen_s libc.stdio.fputs libc.stdio.fgetc libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.2 freopen_s: reopens the file and sets *newstreamptr (K.3.5.2.2p4-p5) */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *w, *f, *r;
  int res;
  w = fopen("ak_fr.txt", "w");
  CHECK(w != NULL, 1);
  fputs("abc", w);
  fclose(w);
  res = fopen_s(&f, "ak_fr.txt", "r");
  CHECK(res == 0 && f != NULL, 2);
  r = (FILE *)1;
  res = freopen_s(&r, "ak_fr.txt", "r", f);
  CHECK(res == 0 && r != NULL, 3);
  CHECK(fgetc(r) == 'a', 4);
  fclose(r);
  CHECK(remove("ak_fr.txt") == 0, 5);
  return 0;
}
