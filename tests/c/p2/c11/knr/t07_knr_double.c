// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// double parameters in an old-style definition.
#include <stdio.h>
int area(w, h) double w; double h; { return (int)(w * h); }
int main(void) {
  printf("%d\n", area(3.5, 4.0));
  return 0;
}

