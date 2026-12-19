// FEATURES: libc.wchar.swscanf_s
// MODE: run
// ORACLE: none
#define __STDC_WANT_LIB_EXT1__ 1
/* K.3.9.2.5p2-p5 swscanf_s runtime constraints: null receiving pointer and null format are violations; a receiving object too small for %ls/%lc is a matching failure */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <wchar.h>
#include <time.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

int main(void) {
  wchar_t b[16];
  int d = 0;
  set_constraint_handler_s(cnt);
  CHECK(swscanf_s(L"42 ok", L"%d %ls", &d, b, (rsize_t)16) == 2, 1);
  CHECK(d == 42 && wcscmp(b, L"ok") == 0, 2);
  CHECK(swscanf_s(L"42", L"%d", NULL) == EOF, 3);  /* null receiving pointer: violation */
  CHECK(hits == 1, 4);
  hits = 0;
  CHECK(swscanf_s(L"42", NULL, &d) == EOF, 5);  /* null format: violation */
  CHECK(hits == 1, 6);
  hits = 0;
  CHECK(swscanf_s(L"abcdef", L"%ls", b, (rsize_t)1) == 0, 7);  /* too small: matching failure */
  CHECK(hits == 0, 8);  /* not a violation */
  CHECK(swscanf_s(L"xy", L"%2lc", b, (rsize_t)1) == 0, 9);  /* too small: matching failure */
  return 0;
}
