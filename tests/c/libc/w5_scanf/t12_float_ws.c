// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: floating conversions skip leading white space */
#include <stdio.h>
int main(void) {
  double d = 0.0;
  float f = 0.0f;
  int i = 0;
  if (sscanf(" 1.5", "%lf", &d) != 1 || d != 1.5) return 1;
  if (sscanf("\t2.5", "%lf", &d) != 1 || d != 2.5) return 2;
  if (sscanf("  -4.5", "%lf", &d) != 1 || d != -4.5) return 3;
  if (sscanf(" 1.25", "%f", &f) != 1 || f != 1.25f) return 4;
  /* white-space-only input is an input failure */
  if (sscanf("   ", "%lf", &d) != EOF) return 5;
  if (sscanf("", "%lf", &d) != EOF) return 6;
  /* the format's own white space directive still works */
  if (sscanf(" 3.5", " %lf", &d) != 1 || d != 3.5) return 7;
  /* other conversions keep skipping white space too */
  if (sscanf("  42", "%d", &i) != 1 || i != 42) return 8;
  return 0;
}
