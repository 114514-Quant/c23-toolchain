// FEATURES: lang.decl.storage-extern
// extern array declaration with unknown bounds, defined with complete type.
#include <stdio.h>
extern int arr[];
int arr[3] = {4, 5, 6};
int main(void) {
  printf("%zu %d %d\n", sizeof(arr), arr[0], arr[2]);
  return 0;
}
