// FEATURES: pp.va-args
// MODE: run
#include <stdio.h>
#define PRINT_ALL(...) printf(__VA_ARGS__)
int main(void) {
  PRINT_ALL("%d %d %d\n", 1, 2, 3);
  PRINT_ALL("hello\n");
  return 0;
}
