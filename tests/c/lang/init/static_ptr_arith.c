// FEATURES: lang.init.static-address
#include <stdio.h>
int arr[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
static int *mid = &arr[5];
static int *end = arr + 10;
int main(void) {
  int *p = &arr[2];
  printf("%d %d %d\n", *mid, (int)(mid - p), (int)(end - arr));
  printf("%d %d\n", *(mid + 2), mid[-1]);
  return 0;
}
