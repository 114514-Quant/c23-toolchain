// FEATURES: pp.func-macro pp.obj-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// __LINE__ reached through several levels of macro nesting reports the
// outermost invocation's line (gcc 13).
#include <stdio.h>
#include <string.h>
#define WHERE() __LINE__
#define N WHERE()
#define NN N
#define WHAT() __FILE__
#define NF WHAT()
int main(void) {
  int a = NN;
  int b = NN;
  const char *f = NF;
  if (a != 14 || b != 15) { printf("a=%d b=%d\n", a, b); return 2; }
  if (strstr(f, "t07") == 0) { printf("f=%s\n", f); return 3; }
  puts("nested ok");
  return 0;
}
