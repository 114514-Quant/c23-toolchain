// FEATURES: pp.empty-args pp.paste
// MODE: run
// Empty macro arguments splice into initializers and pastes.
#include <stdio.h>
#define CAT(a, b) a##b
#define G()
int arr[] = { 1, G() 2, CAT(, 3), CAT(4, ) };
int main(void) {
  printf("%d %d %d %d\n", arr[0], arr[1], arr[2], arr[3]);
  return 0;
}
