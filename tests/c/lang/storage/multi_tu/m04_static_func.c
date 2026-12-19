// FEATURES: lang.decl.linkage-multi-tu lang.decl.storage-static
// FILES: aux/m04_other.c
// A static function in another TU is reachable only through a public wrapper.
#include <stdio.h>
int call_secret(int);
int ticks(void);
int main(void) {
  printf("%d\n", call_secret(5));
  printf("%d\n", ticks());
  printf("%d\n", ticks());
  return 0;
}
