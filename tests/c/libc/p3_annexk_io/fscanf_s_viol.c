// FEATURES: libc.stdio.fscanf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.remove
// MODE: run
// ORACLE: none
/* K.3.5.3.3p2 fscanf_s runtime-constraint violations: null stream, null format and a null receiving pointer are violations; a receiving object too small for %s is a matching failure */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  FILE *f, *f2;
  int d = 0;
  char b[8];
  CHECK(fopen_s(&f, "ak_fsv.txt", "w") == 0, 1);
  CHECK(fprintf(f, "42 abcdef\n") >= 0, 2);
  CHECK(fclose(f) == 0, 3);
  CHECK(fopen_s(&f2, "ak_fsv.txt", "r") == 0, 4);
  set_constraint_handler_s(cnt);
  CHECK(fscanf_s(NULL, "%d", &d) == EOF, 5);  /* null stream: violation */
  CHECK(hits == 1, 6);
  hits = 0;
  CHECK(fscanf_s(f2, NULL, &d) == EOF, 7);  /* null format: violation */
  CHECK(hits == 1, 8);
  hits = 0;
  CHECK(fscanf_s(f2, "%d", NULL) == EOF, 9);  /* null receiving pointer: violation */
  CHECK(hits == 1, 10);
  hits = 0;
  rewind(f2);
  CHECK(fscanf_s(f2, "%s", b, (rsize_t)1) == 0, 12);  /* too small: matching failure */
  CHECK(b[0] == '\0', 13);
  CHECK(hits == 0, 14);  /* not a violation */
  CHECK(fclose(f2) == 0, 15);
  CHECK(remove("ak_fsv.txt") == 0, 16);
  return 0;
}
