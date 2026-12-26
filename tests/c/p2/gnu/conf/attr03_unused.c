// FEATURES: lang.gnu.attr-unused lang.gnu.attribute
// MODE: run
#include <stdio.h>

__attribute__((unused)) static int unused_var = 3;
static int unused_fn(int x) __attribute__((unused));

int main(void) {
  __attribute__((unused)) int local_unused = 1;
  printf("%d\n", unused_var);
  return 0;
}
