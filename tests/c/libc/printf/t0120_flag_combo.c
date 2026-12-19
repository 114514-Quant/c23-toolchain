/* flag combinations on integer conversions */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *b == *a; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%+5d|", 42);
  if (!eq(b, "  +42|")) return 1;
  r = snprintf(b, sizeof b, "%-+5d|", 42);
  if (!eq(b, "+42  |")) return 2;
  r = snprintf(b, sizeof b, "%+5d|", -42);
  if (!eq(b, "  -42|")) return 3;
  r = snprintf(b, sizeof b, "%#10x|", 0xabcu);
  if (!eq(b, "     0xabc|")) return 4;
  r = snprintf(b, sizeof b, "%#-10x|", 0xabcu);
  if (!eq(b, "0xabc     |")) return 5;
  r = snprintf(b, sizeof b, "%08.0d|", 0);
  if (!eq(b, "        |")) return 6;
  r = snprintf(b, sizeof b, "%+08.3d", 42);
  if (!eq(b, "    +042")) return 7;
  r = snprintf(b, sizeof b, "% 12.4d|", -42);
  if (!eq(b, "       -0042|")) return 8;
  return 0;
}
