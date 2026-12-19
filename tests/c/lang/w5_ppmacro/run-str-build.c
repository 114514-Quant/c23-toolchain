// FEATURES: pp.stringize
// MODE: run
// EXIT: 0
// Stringified arguments are real string literals at runtime.
#include <stdio.h>
#include <string.h>
#define STR(x) #x
#define XSTR(x) STR(x)
#define VER 42
int main(void) {
  printf("%s %s %d\n", STR(VER), XSTR(VER), (int)sizeof(STR(abc)));
  return strcmp(XSTR(VER), "42") == 0 ? 0 : 1;
}
