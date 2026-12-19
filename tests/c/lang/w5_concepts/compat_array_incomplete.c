// FEATURES: lang.type.compat
// MODE: run
// 6.2.7p3 - int[] and int[5] are compatible; the composite type is int[5]
#include <stdio.h>
extern int arr[];
int arr[5] = {1, 2, 3, 4, 5};
int main(void) {
  printf("%d %d\n", (int)sizeof(arr), arr[4]);
  return (sizeof(arr) == 5 * sizeof(int) && arr[4] == 5) ? 0 : 1;
}
