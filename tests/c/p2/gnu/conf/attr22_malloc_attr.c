// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stdlib.h>

__attribute__((malloc)) static void *my_alloc(unsigned long n) { return malloc(n); }

int main(void) {
  int *p = my_alloc(4 * sizeof(int));
  for (int i = 0; i < 4; i++)
    p[i] = i * i;
  printf("%d %d\n", p[1], p[3]);
  free(p);
  return 0;
}
