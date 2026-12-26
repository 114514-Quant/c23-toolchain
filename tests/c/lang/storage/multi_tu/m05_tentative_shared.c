// FEATURES: lang.decl.linkage-multi-tu lang.decl.tentative
// FILES: aux/m05_reader.c
// A tentative definition in this TU provides the definition for another TU.
#include <stdio.h>
int tent;
int read_tent(void);
int main(void) {
  printf("%d\n", read_tent());
  tent = 7;
  printf("%d\n", read_tent());
  printf("%d\n", tent);
  return 0;
}
