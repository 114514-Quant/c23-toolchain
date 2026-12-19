// FEATURES: lang.expr.string-literal-obj
// &"..."[i] and *"..." are address constants usable in static initializers
#include <stdio.h>
static const char *tail = &"abcdef"[2];
static const char *mid = "abcdef" + 3;
int main(void) {
  printf("%s\n", tail);
  printf("%s\n", mid);
  printf("%c %s\n", *"xyz", &"xyz"[1]);
  return 0;
}
