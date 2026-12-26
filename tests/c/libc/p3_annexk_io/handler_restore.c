// FEATURES: libc.stdlib.set_constraint_handler_s libc.stdio.fopen_s
// MODE: run
// EXIT: -6
// ORACLE: none
/* K.3.6.1.1 set_constraint_handler_s: sets the runtime-constraint handler; NULL restores abort_handler_s (p3) */
#define __STDC_WANT_LIB_EXT1__ 1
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
  FILE *f;
  set_constraint_handler_s(cnt);
  CHECK(fopen_s(&f, NULL, "r") != 0, 1);
  CHECK(hits == 1, 2);
  hits = 0;
  /* passing NULL restores the default (abort) handler */
  set_constraint_handler_s(NULL);
  fopen_s(&f, NULL, "r");  /* violation -> default handler aborts */
  return 0;  /* not reached */
}
