// FEATURES: lang.std.c11-header-macros
// CFLAGS: -std=gnu11
// ORACLE: gcc
// <stddef.h> in gnu11 mode compiles and provides NULL, size_t, ptrdiff_t, max_align_t
// (FIX-P2-MAN8, ELEC-500).
#include <stddef.h>
#include <stdio.h>

int main(void) {
  char buf[8];
  ptrdiff_t d = &buf[5] - &buf[1];
  printf("%d %d %d\n", NULL == (void *)0, (int)d, (int)(_Alignof(max_align_t) >= 8));
  return 0;
}
