// FEATURES: pp.include-angle
// MODE: run
// C23 6.10.2: the <...> form searches the standard headers
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
int main(void) {
  ptrdiff_t d = -1;
  int ok = 0;
  if (INT_MAX > 1000)
    if (CHAR_BIT == 8)
      if (d < 0)
        ok = 1;
  printf("%d\n", ok);
  return 0;
}
