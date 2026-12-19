// FEATURES: lang.debug.line-table
// CFLAGS: -g
#include <stdio.h>

static const char *classify(int n) {
  if (n < 0) return "neg";
  if (n == 0) return "zero";
  return "pos";
}

int main(void) {
  printf("%s %s %s\n", classify(-3), classify(0), classify(7));
  return 0;
}
