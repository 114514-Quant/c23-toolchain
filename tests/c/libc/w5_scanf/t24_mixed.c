// FEATURES: libc.stdio.sscanf
/* mixed conversions in one format */
#include <stdio.h>
static int eq(const char *a, const char *b) {
  int i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0) return a[i] == 0;
  return 0;
}
int main(void) {
  int a = 0, b = 0;
  double d = 0.0;
  char s[16];
  if (sscanf("x=1;y=2", "x=%d;y=%d", &a, &b) != 2 || a != 1 || b != 2) return 1;
  if (sscanf("12:2.5:hi", "%d:%lf:%2s", &a, &d, s) != 3) return 2;
  if (a != 12 || d != 2.5 || !eq(s, "hi")) return 3;
  if (sscanf("12,34", "%d,%d", &a, &b) != 2 || a != 12 || b != 34) return 4;
  if (sscanf("1 2.5 x", "%d %lf %s", &a, &d, s) != 3) return 5;
  /* a failed conversion in the middle stops the scan */
  if (sscanf("1 x 3", "%d %d %d", &a, &b, &a) != 1) return 6;
  return 0;
}
