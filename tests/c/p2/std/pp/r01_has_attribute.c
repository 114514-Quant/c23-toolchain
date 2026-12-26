// FEATURES: lang.gnu.attribute
// ORACLE: any
#include <stdio.h>
int main(void) {
#if __has_attribute(noreturn)
  printf("attr noreturn\n");
#else
  printf("no attr\n");
#endif
#if __has_attribute(not_an_attribute)
  printf("bad\n");
#else
  printf("attr unknown absent\n");
#endif
  return 0;
}
