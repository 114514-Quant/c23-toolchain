// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// An empty identifier list: the definition takes no parameters.
#include <stdio.h>
int seven() { return 7; }
int main(void) {
  printf("%d\n", seven());
  return 0;
}

