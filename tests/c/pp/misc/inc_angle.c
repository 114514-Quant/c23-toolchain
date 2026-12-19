// FEATURES: pp.include-angle
// ORACLE: any
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", INT_MAX, CHAR_BIT, (int)sizeof(size_t));
  return NULL != NULL ? 1 : 0;
}
