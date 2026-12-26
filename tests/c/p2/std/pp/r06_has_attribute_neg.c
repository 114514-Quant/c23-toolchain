// FEATURES: lang.gnu.attribute
// ORACLE: any
#include <stdio.h>
int main(void) {
#if !__has_attribute(nope) && __has_attribute(aligned)
  printf("neg ok\n");
#endif
  return 0;
}
