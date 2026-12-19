// FEATURES: libc.stdio.printf_s libc.stdio.fprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.fgetc libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.4 printf_s / K.3.5.3.2 fprintf_s: normal formatted output; returns the number of characters transmitted (p5) */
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
  int r = fopen_s(&f, "ak_pf.txt", "w");
  CHECK(r == 0, 1);
  CHECK(fprintf_s(f, "%d %s %c", 42, "ok", 'x') == 7, 2);
  fclose(f);
  f = fopen("ak_pf.txt", "r");
  CHECK(fgetc(f) == '4', 3);
  fclose(f);
  CHECK(remove("ak_pf.txt") == 0, 4);
  CHECK(printf_s("42 ok") == 5, 5);
  return 0;
}
