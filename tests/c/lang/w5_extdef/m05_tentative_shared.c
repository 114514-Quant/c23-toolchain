// FEATURES: lang.decl.tentative lang.decl.linkage-multi-tu
// FILES: aux/m05_reader.c
// A tentative definition here is the one definition; another TU reads it.
#include <stdio.h>
int x;
extern int read_x(void);
int main(void) {
  printf("%d %d\n", x, read_x());
  x = 5;
  printf("%d %d\n", x, read_x());
  return 0;
}
