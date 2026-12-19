// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// K&R parameters keep their declared types inside the definition; the
// caller's promoted int argument is converted back.
#include <stdio.h>
int pair();
int main(void) {
  printf("%d\n", pair(1, 23));
  return 0;
}
int pair(c, s) char c; short s; { return c * 100 + s; }

