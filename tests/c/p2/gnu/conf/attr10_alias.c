// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>

int base_fn(int x) { return x + 10; }
int alias_fn(int x) __attribute__((alias("base_fn")));

int base_var = 42;
extern int alias_var __attribute__((alias("base_var")));

int main(void) {
  printf("%d\n", alias_fn(5));
  printf("%d\n", alias_var);
  return 0;
}
