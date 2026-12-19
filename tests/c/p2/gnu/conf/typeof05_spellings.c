// FEATURES: lang.gnu.typeof lang.std.gnu-ext-pre23
// MODE: run
// CFLAGS: -std=gnu11
// In gnu11 mode the un-prefixed typeof keyword is available (GNU dialect).
#include <stddef.h>
int main(void) {
  int x = 3;
  typeof(x) y = x * 10;
  __typeof__(x) z = x + 10;
  printf("%d %d\n", y, z);
  printf("%zu\n", sizeof(typeof(y)));
  return 0;
}
