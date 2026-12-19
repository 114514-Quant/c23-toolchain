// FEATURES: lang.stmt.do
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 10;
  do {
    printf("body ");
    i++;
  } while (i < 10); /* false on the first check: body still ran once */
  printf("i=%d\n", i);
  int n = 0;
  do
    n++; /* body need not be a block */
  while (0);
  printf("n=%d\n", n);
  return 0;
}
