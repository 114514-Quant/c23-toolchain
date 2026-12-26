// FEATURES: lang.std.knr-def lang.std.nonproto-decl lang.prog.real-c11
// CFLAGS: -std=c11
// ORACLE: any
// K&R definitions and non-prototype declarations together.
#include <stdio.h>
int add();
int sub();
int main(void) {
  printf("%d %d\n", add(2, 3), sub(10, 4));
  return 0;
}
int add(a, b) int a; int b; { return a + b; }
int sub(a, b) int a; int b; { return a - b; }

