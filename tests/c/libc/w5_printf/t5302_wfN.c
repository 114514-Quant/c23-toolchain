/* C23 wf8/wf16/wf32/wf64 fast length modifiers, signed and unsigned */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <stdint.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}

int main(void) {
  char b[80];
  int r;
  r = snprintf(b, sizeof b, "%wf8d", (int_fast8_t)-100);
  if (r != 4 || !eq(b, "-100"))
    return 1;
  r = snprintf(b, sizeof b, "%wf16d", (int_fast16_t)12345);
  if (r != 5 || !eq(b, "12345"))
    return 2;
  r = snprintf(b, sizeof b, "%wf32d", (int_fast32_t)-123456);
  if (r != 7 || !eq(b, "-123456"))
    return 3;
  r = snprintf(b, sizeof b, "%wf64d", (int_fast64_t)-1234567890123LL);
  if (r != 14 || !eq(b, "-1234567890123"))
    return 4;
  r = snprintf(b, sizeof b, "%wf64u", (uint_fast64_t)0);
  if (r != 1 || !eq(b, "0"))
    return 5;
  r = snprintf(b, sizeof b, "%wf8u", (uint_fast8_t)200);
  if (r != 3 || !eq(b, "200"))
    return 6;
  return 0;
}
