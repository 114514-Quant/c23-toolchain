// FEATURES: lang.gnu.attr-weak lang.gnu.attribute
// MODE: run
#include <stdio.h>
// A weak undefined symbol resolves to a null address.
extern int missing __attribute__((weak));
extern void missing_fn(void) __attribute__((weak));

int main(void) {
  printf("%d\n", &missing == 0);
  printf("%d\n", &missing_fn == 0);
  return 0;
}
