// FEATURES: lang.stmt.break-continue lang.stmt.for
// MODE: run
#include <stdio.h>
int main(void) {
  int hits = 0;
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 5; j++) {
      if (j == 2)
        break; /* leaves the inner for only */
      hits++;
    }
  }
  printf("hits=%d\n", hits);
  return 0;
}
