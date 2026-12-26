/* C23 wfN (fastest integer) length modifiers. ORACLE: none (glibc 2.34 predates wfN).
 * Every argument is cast to the matching int_fastN_t / uint_fastN_t type (a vararg of a
 * different width would be undefined behaviour). Verified with glibc 2.39. */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdint.h>
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[128];
  int r;
  r = snprintf(b, sizeof b, "%wf8d", (int_fast8_t)42);
  if (r != 2 || !eq(b, "42")) return 1;
  r = snprintf(b, sizeof b, "%wf8d", (int_fast8_t)-1);
  if (r != 2 || !eq(b, "-1")) return 2;
  r = snprintf(b, sizeof b, "%wf16d", (int_fast16_t)-12345);
  if (r != 6 || !eq(b, "-12345")) return 3;
  r = snprintf(b, sizeof b, "%wf32d", (int_fast32_t)123456);
  if (r != 6 || !eq(b, "123456")) return 4;
  r = snprintf(b, sizeof b, "%wf64d", (int_fast64_t)-5);
  if (r != 2 || !eq(b, "-5")) return 5;
  r = snprintf(b, sizeof b, "%wf8u", (uint_fast8_t)200);
  if (r != 3 || !eq(b, "200")) return 6;
  r = snprintf(b, sizeof b, "%wf64u", (uint_fast64_t)7);
  if (r != 1 || !eq(b, "7")) return 7;
  r = snprintf(b, sizeof b, "%wf16x", (uint_fast16_t)0xab);
  if (r != 2 || !eq(b, "ab")) return 8;
  r = snprintf(b, sizeof b, "%wf32d %wf16d %wf8d", (int_fast32_t)0, (int_fast16_t)0, (int_fast8_t)0);
  if (r != 5 || !eq(b, "0 0 0")) return 9;
  return 0;
}
