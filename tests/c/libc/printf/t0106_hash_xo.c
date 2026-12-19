// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i] == a[i]; i++)
    ;
  return a[i] == b[i];
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%#x", 255u);
  if (r != 4 || !eq(b, "0xff")) return 1;
  r = snprintf(b, sizeof b, "%#X", 255u);
  if (r != 4 || !eq(b, "0XFF")) return 2;
  r = snprintf(b, sizeof b, "%#o", 8u);
  if (r != 3 || !eq(b, "010")) return 3;
  r = snprintf(b, sizeof b, "%#x", 0u);
  if (r != 1 || !eq(b, "0")) return 4;
  r = snprintf(b, sizeof b, "%#o", 0u);
  if (r != 1 || !eq(b, "0")) return 5;
  r = snprintf(b, sizeof b, "%#08x", 0xabcu);
  if (r != 8 || !eq(b, "0x000abc")) return 6;
  r = snprintf(b, sizeof b, "%-#10x|", 0xabcu);
  if (r != 11 || !eq(b, "0xabc     |")) return 7;
  r = snprintf(b, sizeof b, "%#.0o", 0u);
  if (r != 1 || !eq(b, "0")) return 8;
  r = snprintf(b, sizeof b, "%#x|%#X", 0xabcu, 0xabcu);
  if (r != 11 || !eq(b, "0xabc|0XABC")) return 9;
  r = snprintf(b, sizeof b, "%#12x|", 0xabcu);
  if (r != 13 || !eq(b, "       0xabc|")) return 10;
  return 0;
}
