// FEATURES: libc.stdio.fscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.3 fscanf_s: c/s/[ take a (pointer, rsize_t) argument pair (p4); a receiving object too small for the converted input is a matching failure (p5) */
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
  int d = 0;
  char b[16] = {0};
  CHECK(fopen("ak_fs.txt", "w") != NULL, 1);
  f = fopen("ak_fs.txt", "w");
  fputs("42 ok", f);
  fclose(f);
  f = fopen("ak_fs.txt", "r");
  CHECK(fscanf_s(f, "%d %s", &d, b, (rsize_t)sizeof b) == 2, 2);
  CHECK(d == 42 && strcmp(b, "ok") == 0, 3);
  fclose(f);
  remove("ak_fs.txt");
  return 0;
}
