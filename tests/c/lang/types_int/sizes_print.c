// FEATURES: lang.type.int-sizes
// MODE: run
#include <stddef.h>
#include <stdio.h>
int main(void) {
  printf("%zu %zu %zu %zu %zu %zu %zu\n",
         sizeof(short), sizeof(int), sizeof(long), sizeof(long long),
         sizeof(void *), sizeof(size_t), sizeof(ptrdiff_t));
  return 0;
}
