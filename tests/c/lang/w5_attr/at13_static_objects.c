// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: [[maybe_unused]] and [[deprecated]] on objects with static storage.
// ORACLE: any
#include <stdio.h>
[[maybe_unused]] static int counter = 7;
[[deprecated]] static int old_value = 9;
int main(void) {
  printf("%d %d\n", counter, old_value);
  return 0;
}
