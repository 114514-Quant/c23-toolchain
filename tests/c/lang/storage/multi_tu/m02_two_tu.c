// FEATURES: lang.decl.linkage-multi-tu
// FILES: aux/m02_one.c aux/m02_two.c
// Objects and functions from two auxiliary translation units.
#include <stdio.h>
extern int one_val;
extern int two_val;
int get_one(void);
int get_two(void);
int main(void) {
  printf("%d %d\n", one_val, two_val);
  printf("%d\n", get_one() + get_two());
  one_val = 100;
  printf("%d\n", get_one());
  return 0;
}
