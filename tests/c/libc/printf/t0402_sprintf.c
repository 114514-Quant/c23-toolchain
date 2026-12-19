/* sprintf basics and return value (C23 7.21.6.1) */
// FEATURES: libc.stdio.sprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[128];
  int r;
  r = sprintf(b, "%d-%s-%c", 7, "eight", '9');
  if (r != 9 || !eq(b, "7-eight-9")) return 1;
  r = sprintf(b, "%05.2f|%x", 1.5, 48879u);
  if (r != 10 || !eq(b, "01.50|beef")) return 2;
  r = sprintf(b, "");
  if (r != 0 || b[0] != 0) return 3;
  r = sprintf(b, "%%");
  if (r != 1 || !eq(b, "%")) return 4;
  r = sprintf(b, "%ld %lu", -1L, 1UL);
  if (r != 4 || !eq(b, "-1 1")) return 5;
  r = sprintf(b, "%.3s|%3.1s", "abcdef", "xyz");
  if (r != 7 || !eq(b, "abc|  x")) return 6;
  return 0;
}
