// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  char s[8] = {0};
  /* input failure before the first conversion: EOF */
  if (sscanf("", "%d", &a) != EOF) return 1;
  if (sscanf("   ", "%d", &a) != EOF) return 2; /* only whitespace */
  /* matching failure before the first conversion: 0 */
  if (sscanf("x", "%d", &a) != 0) return 3;
  if (sscanf("x", "%s", s) != 1) return 4; /* %s still matches */
  /* partial success: count of assignments made */
  if (sscanf("12 x", "%d %d", &a, &b) != 1 || a != 12) return 5;
  if (sscanf("12 34 x", "%d %d %d", &a, &b, &a) != 2) return 6;
  /* input failure in the middle: count so far */
  if (sscanf("12", "%d %d", &a, &b) != 1) return 7;
  /* EOF for a directive needing input after exhausted input */
  if (sscanf("", " %d", &a) != EOF) return 8;
  /* a format with no conversions returns 0 (or EOF on empty input) */
  if (sscanf("abc", "abc") != 0) return 9;
  if (sscanf("", "abc") != EOF) return 10;
  return 0;
}
