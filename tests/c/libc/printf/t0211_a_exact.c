/* %a exact digit strings and precision (values verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%a", 0.1);
  if (!eq(b, "0x1.999999999999ap-4")) return 1;
  r = snprintf(b, sizeof b, "%.2a", 0.1);
  if (!eq(b, "0x1.9ap-4")) return 2;
  r = snprintf(b, sizeof b, "%.13a", 0.1);
  if (!eq(b, "0x1.999999999999ap-4")) return 3;
  r = snprintf(b, sizeof b, "%#a", 1.0);
  if (!eq(b, "0x1.p+0")) return 4;
  r = snprintf(b, sizeof b, "%.0a", 1.0);
  if (!eq(b, "0x1p+0")) return 5;
  r = snprintf(b, sizeof b, "%a", 1.0 / 3.0);
  if (!eq(b, "0x1.5555555555555p-2")) return 6;
  r = snprintf(b, sizeof b, "%a", 100.0);
  if (!eq(b, "0x1.9p+6")) return 7;
  r = snprintf(b, sizeof b, "%a", 0.0625);
  if (!eq(b, "0x1p-4")) return 8;
  r = snprintf(b, sizeof b, "%a", 65536.0);
  if (!eq(b, "0x1p+16")) return 9;
  r = snprintf(b, sizeof b, "%a", 1e300);
  if (!eq(b, "0x1.7e43c8800759cp+996")) return 10;
  r = snprintf(b, sizeof b, "%a", 1e-300);
  if (!eq(b, "0x1.56e1fc2f8f359p-997")) return 11;
  r = snprintf(b, sizeof b, "%A", 1e300);
  if (!eq(b, "0X1.7E43C8800759CP+996")) return 12;
  r = snprintf(b, sizeof b, "%a", 255.5);
  if (!eq(b, "0x1.ffp+7")) return 13;
  return 0;
}
