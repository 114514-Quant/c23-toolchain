// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
static const char *name(int d) {
  switch (d) {
  case 1: return "one";
  case 2: return "two";
  case 3: return "three";
  default: return "many";
  }
}
int main(void) {
  printf("%s %s %s %s\n", name(1), name(2), name(3), name(9));
  return 0;
}
