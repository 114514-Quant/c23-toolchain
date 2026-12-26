// MODE: run
// FEATURES: lang.decl.typeof
// C23 6.7.2.5: typeof of an array expression is the array type
#include <stdio.h>
int main(void) {
  int arr[5] = { 1, 2, 3, 4, 5 };
  typeof(arr) copy = { 0 };
  copy[2] = 30;
  printf("%d\n", copy[2]);
  printf("%d\n", copy[0]);
  printf("%zu\n", sizeof(copy));
  return 0;
}
