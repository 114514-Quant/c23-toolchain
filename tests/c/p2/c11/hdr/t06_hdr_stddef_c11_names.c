// FEATURES: lang.std.c11-header-macros
// CFLAGS: -std=c11 -pedantic-errors
// ORACLE: gcc
// <stddef.h> in C11 mode: NULL/size_t/offsetof as usual, but nothing C23-only --
// `nullptr` and `unreachable` are ordinary identifiers the program may define
// (FIX-P2-MAN8, ELEC-500).
#include <stddef.h>
#include <stdio.h>

struct S { char c; int i; };
static int nullptr = 3;
static int unreachable(void) { return 4; }

int main(void) {
  int *p = NULL;
  size_t off = offsetof(struct S, i);
  printf("%d %d %d\n", p == 0, nullptr + unreachable(), (int)off);
  return 0;
}
