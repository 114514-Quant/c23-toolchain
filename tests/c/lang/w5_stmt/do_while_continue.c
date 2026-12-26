// FEATURES: lang.stmt.do lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, n = 0;
  do {
    i++;
    if (i % 2)
      continue; /* jumps to the controlling-expression check */
    n++;
  } while (i < 6);
  printf("n=%d i=%d\n", n, i);
  return 0;
}
