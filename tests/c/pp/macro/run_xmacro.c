// FEATURES: pp.func-macro pp.stringize pp.obj-macro
// MODE: run
// X-macro: one list drives both an enum and a string table.
#include <stdio.h>
#define COLORS(X) X(red) X(green) X(blue)
#define AS_ENUM(c) c,
#define AS_STR(c) # c,
enum { COLORS(AS_ENUM) };
static const char *const names[] = { COLORS(AS_STR) };
int main(void) {
  printf("%d\n", red + green + blue);
  printf("%s %s %s\n", names[0], names[1], names[2]);
  return 0;
}
