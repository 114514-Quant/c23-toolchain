// FEATURES: lang.atomic.builtins
#include <stdio.h>
int main(void) {
  int x = 5;
  int r = __sync_val_compare_and_swap(&x, 4, 9);
  int r2 = __sync_val_compare_and_swap(&x, 5, 9);
  _Bool b = __sync_bool_compare_and_swap(&x, 9, 1);
  printf("%d %d %d %d\n", r, r2, b, x);
  return 0;
}
