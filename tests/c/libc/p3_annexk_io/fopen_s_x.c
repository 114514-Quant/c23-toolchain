// FEATURES: libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.2.1 fopen_s: 'x' mode gives exclusive creation; EEXIST is an error, not a runtime-constraint violation */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f, *g;
  int r;
  remove("ak_x.txt");
  r = fopen_s(&f, "ak_x.txt", "wx");
  CHECK(r == 0 && f != NULL, 1);
  fclose(f);
  g = (FILE *)1;
  r = fopen_s(&g, "ak_x.txt", "wx");
  CHECK(r != 0 && g == NULL, 2);  /* EEXIST is an error, not a violation */
  CHECK(hits == 0, 3);
  remove("ak_x.txt");
  return 0;
}
