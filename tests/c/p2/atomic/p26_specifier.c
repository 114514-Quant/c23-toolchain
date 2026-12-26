// FEATURES: lang.atomic.specifier
// _Atomic(T) specifier form.
#include <stdio.h>
int main(void) {
  _Atomic(int) x = 5;
  x += 3;
  printf("%d\n", x);
  _Atomic(long) l = 7;
  l *= 6;
  printf("%ld\n", l);
  return 0;
}
