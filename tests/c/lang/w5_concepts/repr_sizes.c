// FEATURES: lang.type.int-sizes
// MODE: run
// 6.2.5 + 6.2.6.1 - object sizes on LP64 (x86-64)
#include <stdio.h>
int main(void) {
  printf("%zu %zu %zu %zu %zu %zu %zu %zu\n",
         sizeof(char), sizeof(short), sizeof(int), sizeof(long),
         sizeof(long long), sizeof(void *), sizeof(float), sizeof(double));
  return 0;
}
